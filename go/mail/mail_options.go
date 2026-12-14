//ff:func feature=mail type=util control=sequence
//ff:what mailOptions — 선택 입력 로그 이름(labelName)·default-from·default-base-url 을 읽는다
package mail

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// mailOptions reads the optional inputs SendAccountMail and
// SendSecurityNotice share: the log label named labelName, default-from and
// default-base-url. Missing means "".
func mailOptions(ctx toulmin.Context, backing toulmin.Backing, labelName string) (label, defaultFrom, defaultBase string, err error) {
	label, err = toulmin.OptArg[string](ctx, backing, labelName)
	if err != nil {
		return "", "", "", err
	}
	defaultFrom, err = toulmin.OptArg[string](ctx, backing, "default-from")
	if err != nil {
		return "", "", "", err
	}
	defaultBase, err = toulmin.OptArg[string](ctx, backing, "default-base-url")
	if err != nil {
		return "", "", "", err
	}
	return label, defaultFrom, defaultBase, nil
}
