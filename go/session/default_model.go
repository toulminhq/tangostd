//ff:func feature=session type=util control=sequence
//ff:what Init — do 함수(Set/Get/Delete)가 쓰는 패키지 기본 세션 모델 주입
package session

var defaultModel SessionModel

// Init sets the package-level SessionModel used by the Set, Get and Delete do functions.
func Init(model SessionModel) {
	defaultModel = model
}
