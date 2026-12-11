//ff:func feature=file type=util control=sequence
//ff:what s3File.Delete — DeleteObject on the bucket; an already missing key (NoSuchKey/404) is success
package file

import (
	"context"

	"github.com/aws/aws-sdk-go-v2/aws"
	"github.com/aws/aws-sdk-go-v2/service/s3"
)

// Delete removes key from the bucket. A missing key (NoSuchKey or a 404
// response) is not an error: deleting is idempotent (HTTP 204 either way).
func (f *s3File) Delete(ctx context.Context, key string) error {
	_, err := f.client.DeleteObject(ctx, &s3.DeleteObjectInput{
		Bucket: aws.String(f.bucket),
		Key:    aws.String(key),
	})
	if isNotFound(err) {
		return nil
	}
	return err
}
