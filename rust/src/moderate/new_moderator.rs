use toulmin::Graph;

use super::Moderator;

/// `Moderator`를 만든다(Go `NewModerator`).
pub fn new_moderator(g: Graph) -> Moderator {
    Moderator { graph: g }
}
