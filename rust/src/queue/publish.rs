use std::any::Any;
use std::error::Error;
use std::rc::Rc;

use tangine::{arg, opt_arg, Context, Spec};

use super::apply_publish_opts::apply_publish_opts;
use super::init::{ErrNotInitialized, STATE};
use super::publish_option::PublishOption;
use super::with_delay::with_delay;
use super::with_priority::with_priority;
use crate::internal::marshal;

/// 발행 do(Go `Publish`). payload를 JSON으로 직렬화해 지금 백엔드에 옵션과 함께 넘긴다.
///
/// 입력:
///   - topic (string, 필수)
///   - payload (any, 필수, null 아님) — JSON 직렬화
///   - delay (int64, 선택) — 전달 지연(초). memory는 무시
///   - priority (string, 선택) — "high", "normal"(기본), "low". memory는 무시
///
/// 오류: `init`/`set_backend` 전이면 [`ErrNotInitialized`], 입력 누락·형 오류, JSON 직렬화
/// 실패, 백엔드 오류(memory는 처음 실패한 핸들러의 오류). 구독자 없는 토픽은 오류가 아니다.
/// Go의 `WithTx` 경로(ctx에 실린 트랜잭션이면 `PublishTx`)는 tangine `Context`에 Go
/// context가 없어 옮기지 않았고, 늘 `Backend::publish`로 보낸다.
pub fn publish(ctx: &dyn Context, specs: &[Rc<dyn Spec>]) -> Result<(), Box<dyn Error>> {
    let b = {
        let st = STATE.lock().unwrap_or_else(|e| e.into_inner());
        match (&st.backend, st.inited) {
            (Some(b), true) => b.clone(),
            _ => return Err(Box::new(ErrNotInitialized)),
        }
    };
    let topic = arg::<String>(ctx, specs, "topic")?;
    let payload = arg::<Rc<dyn Any>>(ctx, specs, "payload")?;
    let delay = opt_arg::<i64>(ctx, specs, "delay")?;
    let priority = opt_arg::<String>(ctx, specs, "priority")?;
    let mut opts: Vec<PublishOption> = vec![with_delay(delay)];
    if !priority.is_empty() {
        opts.push(with_priority(&priority));
    }
    let data = marshal(payload.as_ref())?;
    b.publish(&topic, data.as_bytes(), &apply_publish_opts(&opts))
}
