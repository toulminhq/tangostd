use std::any::Any;
use std::rc::Rc;

use toulmin::{Context, MapContext};

use super::{Author, Channel, Content, ContentContext};
use crate::internal::{nil, AnyMap};

/// 콘텐츠와 사실을 정해진 키로 ctx에 넣는다(Go `buildModerateContext`). Rust 경로는 map만
/// 걸으므로 `author`·`channel`은 Go 필드 이름을 키로 한 map이다(`author.Verified`,
/// `author.PostCount`(`i64`), `author.TrustScore`, `channel.Type`, `channel.AgeGated` …).
/// 없는 작성자·채널은 nil이다.
pub(super) fn build_moderate_context(content: &Content, cc: &ContentContext) -> Rc<dyn Context> {
    let ctx = MapContext::new();
    ctx.set("body", Rc::new(content.body.clone()));
    ctx.set("mediaURLs", Rc::new(content.media_urls.clone()));
    ctx.set("contentType", Rc::new(content.content_type.clone()));
    ctx.set("contentMetadata", Rc::new(content.metadata.clone()));
    ctx.set(
        "author",
        cc.author
            .as_ref()
            .map_or_else(nil, |a| Rc::new(author_fields(a)) as Rc<dyn Any>),
    );
    ctx.set(
        "channel",
        cc.channel
            .as_ref()
            .map_or_else(nil, |c| Rc::new(channel_fields(c)) as Rc<dyn Any>),
    );
    ctx.set("metadata", Rc::new(cc.metadata.clone()));
    Rc::new(ctx)
}

/// 작성자를 Go 필드 이름 map으로 바꾼다.
pub(super) fn author_fields(a: &Author) -> AnyMap {
    AnyMap::from([
        ("ID".to_string(), Rc::new(a.id.clone()) as Rc<dyn Any>),
        ("Verified".to_string(), Rc::new(a.verified)),
        ("PostCount".to_string(), Rc::new(a.post_count)),
        ("TrustScore".to_string(), Rc::new(a.trust_score)),
    ])
}

/// 채널을 Go 필드 이름 map으로 바꾼다.
pub(super) fn channel_fields(c: &Channel) -> AnyMap {
    AnyMap::from([
        ("ID".to_string(), Rc::new(c.id.clone()) as Rc<dyn Any>),
        ("Type".to_string(), Rc::new(c.r#type.clone())),
        ("AgeGated".to_string(), Rc::new(c.age_gated)),
    ])
}
