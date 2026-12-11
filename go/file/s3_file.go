//ff:type feature=file type=model
//ff:what s3File — FileModel backed by an S3 client and bucket
package file

import "github.com/aws/aws-sdk-go-v2/service/s3"

type s3File struct {
	client *s3.Client
	bucket string
}
