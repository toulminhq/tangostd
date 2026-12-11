//ff:func feature=storage type=util control=sequence
//ff:what TestNewS3Client — region applied; custom endpoint means path style; a config load failure is an error
package storage

import (
	"context"
	"testing"
)

func TestNewS3Client(t *testing.T) {
	isolateAWSEnv(t)
	ctx := context.Background()
	c, err := newS3Client(ctx, "", "ap-northeast-2")
	if err != nil {
		t.Fatal(err)
	}
	if o := c.Options(); o.Region != "ap-northeast-2" || o.BaseEndpoint != nil || o.UsePathStyle {
		t.Fatalf("AWS default: %+v", o)
	}
	c, err = newS3Client(ctx, "http://minio:9000", "us-east-1")
	if err != nil {
		t.Fatal(err)
	}
	if o := c.Options(); o.BaseEndpoint == nil || *o.BaseEndpoint != "http://minio:9000" || !o.UsePathStyle {
		t.Fatalf("custom endpoint: %+v", o)
	}
	t.Setenv("AWS_PROFILE", "no-such-profile")
	if _, err := newS3Client(ctx, "", "us-east-1"); err == nil {
		t.Fatal("missing profile: want error")
	}
}
