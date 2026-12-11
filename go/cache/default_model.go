//ff:func feature=cache type=util control=sequence
//ff:what Init — do 함수(Set/Get/Delete)가 쓰는 패키지 기본 캐시 모델 주입
package cache

var defaultModel CacheModel

// Init sets the package-level CacheModel used by the Set, Get and Delete do functions.
func Init(model CacheModel) {
	defaultModel = model
}
