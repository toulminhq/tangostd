//ff:func feature=moderate type=rule control=sequence
//ff:what HasMinPosts — rule: 입력 post-count 가 기준 수(MinPostsSpec 또는 입력 min-posts) 이상이면 +1, 아니면 -1
package moderate

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// HasMinPosts is a rule: +1 when the input post-count is at least the
// minimum post count, -1 otherwise. The minimum comes from a *MinPostsSpec
// anywhere in backing (TANGO 기준 clause or Go .With); without one it is the
// input min-posts (also accepted as the typed Spec MinPostsSpec). Both
// numbers accept int64 (TANGO literals), int or float64. A missing or
// mistyped input is -1 with the input error as evidence. With Moderator, bind
// post-count to the author: InSpec{Name: "post-count", Path: []string{"author", "PostCount"}}.
func HasMinPosts(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	count, err := argNum(ctx, backing, "post-count")
	if err != nil {
		return -1, err
	}
	var minPosts float64
	if mp, ok := specOf[*MinPostsSpec](backing); ok {
		minPosts = float64(mp.MinPosts)
	} else if minPosts, err = argNum(ctx, backing, "min-posts"); err != nil {
		return -1, err
	}
	if count < minPosts {
		return -1, nil
	}
	return 1, nil
}
