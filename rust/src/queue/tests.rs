use std::any::Any;
use std::collections::HashMap;
use std::error::Error;
use std::rc::Rc;
use std::sync::mpsc::{self, Receiver, Sender};
use std::sync::{Arc, Mutex, MutexGuard};
use std::thread;
use std::time::Duration;

use toulmin::{MapContext, Spec};

use super::apply_publish_opts::apply_publish_opts;
use super::dispatch_message::dispatch_message;
use super::init::{Handler, STATE};
use super::memory_backend::MemoryBackend;
use super::new_memory_backend::new_memory_backend;
use super::*;
use crate::internal::testutil::lit;

/// 전역 큐 상태를 만지는 시험을 차례로 돌린다.
static GLOBAL: Mutex<()> = Mutex::new(());

fn lock() -> MutexGuard<'static, ()> {
    GLOBAL.lock().unwrap_or_else(|e| e.into_inner())
}

/// JSON으로 직렬화할 수 없는 값(Go `make(chan int)`).
struct Chan;

#[derive(Default)]
struct Rec {
    topic: String,
    data: String,
    tx: Option<String>,
    cfg: PublishConfig,
}

/// 마지막 발행을 기록하고 원하면 실패하는 백엔드(Go `fakeBackend`). `start`는 started로
/// 알리고(있으면) stop이 올 때까지 막는다.
#[derive(Default)]
struct FakeBackend {
    rec: Mutex<Rec>,
    err: Mutex<Option<String>>,
    started: Mutex<Option<Sender<()>>>,
}

impl FakeBackend {
    fn with_started(err: Option<&str>) -> (Arc<Self>, Receiver<()>) {
        let (tx, rx) = mpsc::channel();
        let fb = FakeBackend {
            err: Mutex::new(err.map(str::to_string)),
            started: Mutex::new(Some(tx)),
            ..Default::default()
        };
        (Arc::new(fb), rx)
    }

    fn fail(&self) -> Option<String> {
        self.err.lock().unwrap().clone()
    }

    fn rec(&self) -> MutexGuard<'_, Rec> {
        self.rec.lock().unwrap()
    }
}

impl Backend for FakeBackend {
    fn publish(&self, topic: &str, data: &[u8], cfg: &PublishConfig) -> Result<(), Box<dyn Error>> {
        let mut r = self.rec();
        r.topic = topic.into();
        r.data = String::from_utf8_lossy(data).into();
        r.cfg = cfg.clone();
        self.fail().map_or(Ok(()), |e| Err(e.into()))
    }

    fn publish_tx(
        &self,
        tx: Option<&dyn Any>,
        topic: &str,
        data: &[u8],
        cfg: &PublishConfig,
    ) -> Result<(), Box<dyn Error>> {
        let mut r = self.rec();
        r.tx = tx
            .and_then(|t| t.downcast_ref::<&str>())
            .map(|s| s.to_string());
        r.topic = topic.into();
        r.data = String::from_utf8_lossy(data).into();
        r.cfg = cfg.clone();
        self.fail().map_or(Ok(()), |e| Err(e.into()))
    }

    fn as_starter(&self) -> Option<&dyn Starter> {
        Some(self)
    }
}

impl Starter for FakeBackend {
    fn start(&self, stop: &Receiver<()>) -> Result<(), Box<dyn Error + Send + Sync>> {
        if let Some(s) = self.started.lock().unwrap().take() {
            let _ = s.send(());
        }
        let _ = stop.recv();
        self.fail().map_or(Ok(()), |e| Err(e.into()))
    }
}

fn cfg(delay: i64, priority: &str) -> PublishConfig {
    PublishConfig {
        delay,
        priority: priority.into(),
    }
}

fn reset() {
    close().unwrap();
}

fn s(name: &str, v: &str) -> Rc<dyn Spec> {
    lit(name, v.to_string())
}

#[test]
fn test_funcs() {
    FUNCS
        .check(concat!(env!("CARGO_MANIFEST_DIR"), "/src/queue"))
        .unwrap();
}

#[test]
fn test_apply_publish_opts() {
    assert_eq!(apply_publish_opts(&[]), cfg(0, "normal"));
    let opts = [with_delay(10), with_priority("high"), with_priority("low")];
    assert_eq!(apply_publish_opts(&opts), cfg(10, "low"));
}

#[test]
fn test_close() {
    let _g = lock();
    close().unwrap();

    let (fb, started) = FakeBackend::with_started(None);
    set_backend(fb);
    let (_keep, stop) = mpsc::channel::<()>();
    let (errc_tx, errc) = mpsc::channel();
    thread::spawn(move || {
        let _ = errc_tx.send(start(stop).map_err(|e| e.to_string()));
    });
    started.recv().unwrap();
    close().unwrap();
    // Go는 select default로 본다. 여기서는 start가 돌아온 뒤 결과를 보내는 사이의 틈 때문에
    // 짧게 기다린다(close가 start보다 먼저 돌아오면 done이 아직 있어 아래 상태 검사가 깨진다).
    match errc.recv_timeout(Duration::from_secs(5)) {
        Ok(r) => r.expect("Start"),
        Err(_) => panic!("Close returned before Start"),
    }
    let st = STATE.lock().unwrap();
    assert!(
        !st.inited
            && st.handlers.is_none()
            && st.backend.is_none()
            && st.cancel.is_none()
            && st.done.is_none(),
        "state not reset"
    );
}

#[test]
fn test_dispatch_message() {
    let got = Arc::new(Mutex::new(String::new()));
    let g = got.clone();
    let ok: Handler = Arc::new(move |msg: &[u8]| {
        *g.lock().unwrap() = String::from_utf8_lossy(msg).into();
        Ok(())
    });
    let fail: Handler = Arc::new(|_: &[u8]| Err("boom".into()));
    let hs = HashMap::from([
        ("ok".to_string(), vec![ok]),
        ("fail".to_string(), vec![fail]),
    ]);
    assert_eq!(dispatch_message(&hs, "none", b""), "done");
    assert_eq!(dispatch_message(&hs, "ok", b"m"), "done");
    assert_eq!(*got.lock().unwrap(), "m");
    assert_eq!(dispatch_message(&hs, "fail", b""), "failed");
}

#[test]
#[ignore = "OpenTelemetry extractTraceparent는 옮기지 않았다(비공개, 호출자 없음, opentelemetry 크레이트가 의존성에 없음)"]
fn test_extract_traceparent() {}

#[test]
#[ignore = "OpenTelemetry injectTraceparent는 옮기지 않았다(비공개, 호출자 없음, opentelemetry 크레이트가 의존성에 없음)"]
fn test_inject_traceparent() {}

#[test]
fn test_init() {
    let _g = lock();
    reset();
    assert!(init("postgres").is_err(), "postgres: want error");
    assert!(
        !STATE.lock().unwrap().inited,
        "failed Init must not initialize"
    );
    init("memory").unwrap();
    {
        let st = STATE.lock().unwrap();
        assert!(
            st.inited && st.handlers.is_some() && st.backend.is_some(),
            "memory: state not set"
        );
    }
    reset();
}

#[test]
fn test_memory_backend_publish() {
    let _g = lock();
    reset();
    init("memory").unwrap();
    let m = MemoryBackend;
    m.publish("none", b"", &PublishConfig::default())
        .expect("none");

    let calls = Arc::new(Mutex::new(Vec::<String>::new()));
    let (c1, c2, c3) = (calls.clone(), calls.clone(), calls.clone());
    subscribe("t", move |msg| {
        c1.lock()
            .unwrap()
            .push(format!("1:{}", String::from_utf8_lossy(msg)));
        Ok(())
    });
    subscribe("t", move |_| {
        c2.lock().unwrap().push("2".into());
        Err("boom".into())
    });
    subscribe("t", move |_| {
        c3.lock().unwrap().push("3".into());
        Ok(())
    });
    let err = m.publish("t", b"m", &cfg(30, "high")).unwrap_err();
    assert_eq!(err.to_string(), "boom");
    assert_eq!(*calls.lock().unwrap(), ["1:m", "2"]);
    reset();
}

#[test]
fn test_memory_backend_publish_tx() {
    let err = MemoryBackend
        .publish_tx(None, "t", b"", &PublishConfig::default())
        .unwrap_err();
    assert!(err.is::<ErrTxUnsupported>(), "got {err}");
}

#[test]
fn test_new_memory_backend() {
    // Go는 *memoryBackend 형 단언. 여기서는 Starter가 아니고 tx 발행을 거부하는 것으로 본다.
    let b = new_memory_backend();
    assert!(b.as_starter().is_none());
    assert!(b
        .publish_tx(None, "t", b"", &PublishConfig::default())
        .unwrap_err()
        .is::<ErrTxUnsupported>());
}

#[test]
fn test_publish() {
    let _g = lock();
    let ctx = MapContext::new();
    reset();

    let err = publish(&ctx, &[s("topic", "t"), s("payload", "data")]).unwrap_err();
    assert!(err.is::<ErrNotInitialized>(), "before init: {err}");

    init("memory").unwrap();
    let results = Arc::new(Mutex::new(HashMap::<String, String>::new()));
    for (topic, key) in [("topic.a", "a"), ("topic.b", "b")] {
        let r = results.clone();
        subscribe(topic, move |msg| {
            r.lock()
                .unwrap()
                .insert(key.into(), String::from_utf8_lossy(msg).into());
            Ok(())
        });
    }
    let hello = HashMap::from([("hello".to_string(), "world".to_string())]);
    publish(&ctx, &[s("topic", "topic.a"), lit("payload", hello)]).unwrap();
    publish(
        &ctx,
        &[
            s("topic", "topic.b"),
            s("payload", "beta"),
            lit("delay", 30i64),
            s("priority", "high"),
        ],
    )
    .unwrap();
    {
        let r = results.lock().unwrap();
        assert_eq!(
            (r["a"].as_str(), r["b"].as_str()),
            (r#"{"hello":"world"}"#, r#""beta""#)
        );
    }
    publish(&ctx, &[s("topic", "no.subscriber"), s("payload", "x")]).expect("no subscriber");
    subscribe("fail", |_| Err("boom".into()));
    let err = publish(&ctx, &[s("topic", "fail"), lit("payload", 1i64)]).unwrap_err();
    assert_eq!(err.to_string(), "boom", "handler error");

    let bad: [(&str, Vec<Rc<dyn Spec>>); 5] = [
        ("missing topic", vec![s("payload", "x")]),
        ("missing payload", vec![s("topic", "t")]),
        (
            "bad delay",
            vec![s("topic", "t"), s("payload", "x"), s("delay", "30")],
        ),
        (
            "bad priority",
            vec![s("topic", "t"), s("payload", "x"), lit("priority", 1i64)],
        ),
        ("marshal", vec![s("topic", "t"), lit("payload", Chan)]),
    ];
    for (name, specs) in bad {
        assert!(publish(&ctx, &specs).is_err(), "{name}: want error");
    }

    let fb = Arc::new(FakeBackend::default());
    set_backend(fb.clone());
    publish(
        &ctx,
        &[
            s("topic", "t"),
            s("payload", "x"),
            lit("delay", 30i64),
            s("priority", "low"),
        ],
    )
    .unwrap();
    {
        let r = fb.rec();
        assert_eq!(
            (r.topic.as_str(), r.data.as_str(), &r.cfg),
            ("t", r#""x""#, &cfg(30, "low"))
        );
    }
    publish(&ctx, &[s("topic", "t"), lit("payload", 1i64)]).unwrap();
    {
        let r = fb.rec();
        assert_eq!(
            (r.data.as_str(), &r.cfg),
            ("1", &cfg(0, "normal")),
            "defaults"
        );
    }
    assert!(
        publish(&ctx, &[s("topic", "t"), lit("payload", ())]).is_err(),
        "null payload: want error"
    );
    reset();
}

#[test]
fn test_publish_tx() {
    let _g = lock();
    reset();
    let kv = HashMap::from([("k".to_string(), "v".to_string())]);

    let err = publish_tx(None, "t", &kv, &[]).unwrap_err();
    assert!(err.is::<ErrNotInitialized>(), "not initialized: {err}");
    init("memory").unwrap();
    let err = publish_tx(None, "t", &kv, &[]).unwrap_err();
    assert!(err.is::<ErrTxUnsupported>(), "memory: {err}");
    assert!(
        publish_tx(None, "t", &Chan, &[]).is_err(),
        "marshal: want error"
    );

    let fb = Arc::new(FakeBackend::default());
    set_backend(fb.clone());
    publish_tx(
        Some(&"tx1"),
        "order.created",
        &7i64,
        &[with_delay(5), with_priority("high")],
    )
    .unwrap();
    {
        let r = fb.rec();
        assert_eq!(
            (r.tx.as_deref(), r.topic.as_str(), r.data.as_str(), &r.cfg),
            (Some("tx1"), "order.created", "7", &cfg(5, "high"))
        );
    }
    reset();
}

#[test]
#[ignore = "WithTx는 옮기지 않았다: toulmin Context에 Go context.Context가 없어 Publish do가 트랜잭션을 받을 길이 없다(publish_tx를 직접 부른다)"]
fn test_publish_with_tx() {}

#[test]
fn test_set_backend() {
    let _g = lock();
    reset();

    let fb: Arc<dyn Backend> = Arc::new(FakeBackend::default());
    set_backend(fb.clone());
    {
        let st = STATE.lock().unwrap();
        assert!(
            st.inited
                && st.backend.as_ref().is_some_and(|b| Arc::ptr_eq(b, &fb))
                && st.handlers.is_some(),
            "fresh SetBackend: state not set"
        );
    }
    subscribe("t", |_| Ok(()));
    set_backend(Arc::new(FakeBackend::default()));
    assert_eq!(
        STATE.lock().unwrap().handlers.as_ref().unwrap()["t"].len(),
        1,
        "handlers lost across SetBackend"
    );
    reset();
}

#[test]
fn test_start() {
    let _g = lock();
    reset();

    init("memory").unwrap();
    let (stop_tx, stop) = mpsc::channel();
    stop_tx.send(()).unwrap();
    start(stop).expect("memory");

    let (fb, started) = FakeBackend::with_started(Some("boom"));
    set_backend(fb);
    let (stop_tx, stop) = mpsc::channel();
    let (errc_tx, errc) = mpsc::channel();
    thread::spawn(move || {
        let _ = errc_tx.send(start(stop).map_err(|e| e.to_string()));
    });
    started.recv().unwrap();
    stop_tx.send(()).unwrap();
    let got = errc.recv_timeout(Duration::from_secs(5)).unwrap();
    assert_eq!(got.unwrap_err(), "boom", "starter");
    reset();
}

#[test]
fn test_subscribe() {
    let _g = lock();
    reset();
    init("memory").unwrap();
    let order = Arc::new(Mutex::new(Vec::new()));
    for n in [1, 2] {
        let o = order.clone();
        subscribe("t", move |_| {
            o.lock().unwrap().push(n);
            Ok(())
        });
    }
    let hs = STATE.lock().unwrap().handlers.as_ref().unwrap()["t"].clone();
    assert_eq!(hs.len(), 2, "handlers");
    for h in hs {
        let _ = h(b"");
    }
    assert_eq!(*order.lock().unwrap(), [1, 2]);
    reset();
}

#[test]
fn test_subscribe_before_init_panics() {
    let _g = lock();
    reset();
    let r = std::panic::catch_unwind(|| subscribe("t", |_| Ok(())));
    assert!(r.is_err());
}

#[test]
fn test_with_delay() {
    let mut c = cfg(0, "high");
    with_delay(30)(&mut c);
    assert_eq!(c, cfg(30, "high"));
}

#[test]
fn test_with_priority() {
    let mut c = cfg(5, "");
    with_priority("high")(&mut c);
    assert_eq!(c, cfg(5, "high"));
}

#[test]
#[ignore = "WithTx는 옮기지 않았다(test_publish_with_tx 참고)"]
fn test_with_tx() {}
