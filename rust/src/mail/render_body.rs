use std::error::Error;

use serde_json::Value;

/// 본문 템플릿 src에 data를 채운다(Go `renderBody`는 `text/template`). 문법은 Rust `format!`과
/// 같은 꼴의 이름 자리표시다: `{link}`, 점으로 잇는 `{a.b}`, 글자 그대로의 중괄호는 `{{`·`}}`.
/// 닫히지 않은 `{`나 짝 없는 `}`는 해석 오류, 없는 이름이나 객체가 아닌 값의 필드는 실행
/// 오류다. 문자열은 그대로, 다른 값은 JSON 꼴로 쓴다.
pub(super) fn render_body(src: &str, data: &Value) -> Result<String, Box<dyn Error>> {
    render(src, data, false)
}

/// [`render_body`]와 같고, html이면 채운 값의 `& < > " '`와 NUL을 HTML 문자 참조로 바꾼다
/// (Go `html/template`과 달리 문맥(속성·스크립트 등)을 가리지 않는다).
pub(super) fn render(src: &str, data: &Value, html: bool) -> Result<String, Box<dyn Error>> {
    let mut out = String::new();
    let mut rest = src;
    while let Some(i) = rest.find(['{', '}']) {
        out.push_str(&rest[..i]);
        let (brace, after) = (rest.as_bytes()[i], &rest[i + 1..]);
        if after.as_bytes().first() == Some(&brace) {
            out.push(brace as char);
            rest = &after[1..];
            continue;
        }
        if brace == b'}' {
            return Err(format!(
                "template: unmatched `}}` at byte {}",
                src.len() - rest.len() + i
            )
            .into());
        }
        let Some(end) = after.find('}') else {
            return Err("template: unclosed `{`".into());
        };
        let name = after[..end].trim();
        let v = lookup(data, name)?;
        let s = match v {
            Value::String(s) => s.clone(),
            other => other.to_string(),
        };
        out.push_str(&if html { escape_html(&s) } else { s });
        rest = &after[end + 1..];
    }
    out.push_str(rest);
    Ok(out)
}

fn lookup<'a>(data: &'a Value, name: &str) -> Result<&'a Value, Box<dyn Error>> {
    if name.is_empty() {
        return Err("template: empty placeholder `{}`".into());
    }
    let mut cur = data;
    for field in name.split('.') {
        cur = match cur {
            Value::Object(m) => m
                .get(field)
                .ok_or_else(|| format!("template: no value for `{name}`"))?,
            Value::Null => return Err(format!("template: nil data; no entry for `{name}`").into()),
            other => {
                return Err(
                    format!("template: can't read field {field} of {other} in `{name}`").into(),
                )
            }
        };
    }
    Ok(cur)
}

fn escape_html(s: &str) -> String {
    let mut out = String::with_capacity(s.len());
    for c in s.chars() {
        match c {
            '&' => out.push_str("&amp;"),
            '<' => out.push_str("&lt;"),
            '>' => out.push_str("&gt;"),
            '"' => out.push_str("&#34;"),
            '\'' => out.push_str("&#39;"),
            '\0' => out.push('\u{FFFD}'),
            c => out.push(c),
        }
    }
    out
}
