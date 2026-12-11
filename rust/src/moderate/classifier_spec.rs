use std::fmt;
use std::rc::Rc;

use super::Classifier;

/// 분류기 기반 규칙의 기준(Go `ClassifierSpec`). Go nil 분류기는 `None`이다.
#[derive(Clone, Default)]
pub struct ClassifierSpec {
    pub classifier: Option<Rc<dyn Classifier>>,
}

impl fmt::Debug for ClassifierSpec {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.debug_struct("ClassifierSpec")
            .field(
                "classifier",
                &self.classifier.as_ref().map(|_| "Classifier"),
            )
            .finish()
    }
}
