use toulmin::Graph;

use super::Flags;

impl Flags {
    /// 기능 그래프를 등록한다(Go `Flags.Register`). 같은 이름을 다시 등록하면 그래프만 바뀌고
    /// 순서는 처음 자리 그대로다.
    pub fn register(&mut self, name: &str, g: Graph) {
        if !self.features.contains_key(name) {
            self.order.push(name.to_string());
        }
        self.features.insert(name.to_string(), g);
    }
}
