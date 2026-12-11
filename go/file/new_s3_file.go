//ff:func feature=file type=util control=sequence
//ff:what NewS3File — FileModel backed by an S3 client and bucket
package file

import "github.com/aws/aws-sdk-go-v2/service/s3"

// NewS3File creates a FileModel backed by AWS S3.
func NewS3File(client *s3.Client, bucket string) FileModel {
	return &s3File{client: client, bucket: bucket}
}
