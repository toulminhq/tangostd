use std::fmt::Write;

use super::machine::Machine;

impl Machine {
    /// 등록한 전이로 Mermaid `stateDiagram-v2` 문자열을 만든다(등록 순서).
    pub fn mermaid(&self) -> String {
        let mut b = String::from("stateDiagram-v2\n");
        for key in &self.order {
            let t = &self.transitions[key];
            let _ = writeln!(b, "    {} --> {} : {}", t.from, t.to, t.event);
        }
        b
    }
}
