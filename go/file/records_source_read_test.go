//go:build linux

//ff:func feature=file type=util control=sequence
//ff:what repeatingTSV.Read — generate the next TSV fragment
package file

func (s *repeatingTSV) Read(p []byte) (int, error) {
	n := copy(p, s.row[s.i:])
	s.i = (s.i + n) % len(s.row)
	return n, nil
}
