//ff:func feature=diagnostic type=util control=iteration dimension=1
//ff:what goFiles — 폴더들의 손으로 쓴 Go 파일 경로(시험·_gen 제외). 못 읽는 폴더는 오류로 모은다
package diagnostic

import "os"

// goFiles lists the hand-written Go files of dirs in directory order;
// unreadable directories are added to errs.
func goFiles(dirs []string, errs *[]error) []string {
	var paths []string
	for _, dir := range dirs {
		entries, err := os.ReadDir(dir)
		if err != nil {
			*errs = append(*errs, err)
		}
		paths = append(paths, handWritten(dir, entries)...)
	}
	return paths
}
