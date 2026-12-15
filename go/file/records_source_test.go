//go:build linux

//ff:type feature=file type=model
//ff:what repeatingTSV — constant-space synthetic TSV input
package file

type repeatingTSV struct {
	row string
	i   int
}
