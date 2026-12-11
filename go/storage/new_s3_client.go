//ff:func feature=storage type=util control=sequence
//ff:what newS3Client — S3 client from the SDK default config; a custom endpoint switches to path style
package storage

import (
	"context"

	"github.com/aws/aws-sdk-go-v2/aws"
	"github.com/aws/aws-sdk-go-v2/config"
	"github.com/aws/aws-sdk-go-v2/service/s3"
)

// newS3Client accepts ctx so that config.LoadDefaultConfig participates in
// request cancellation (EC2 IMDS / STS lookups honor ctx). A non-empty
// endpoint (MinIO, LocalStack, R2, ...) becomes BaseEndpoint with path style.
func newS3Client(ctx context.Context, endpoint, region string) (*s3.Client, error) {
	cfg, err := config.LoadDefaultConfig(ctx,
		config.WithRegion(region),
	)
	if err != nil {
		return nil, err
	}
	opts := func(o *s3.Options) {
		if endpoint != "" {
			o.BaseEndpoint = aws.String(endpoint)
			o.UsePathStyle = true
		}
	}
	return s3.NewFromConfig(cfg, opts), nil
}
