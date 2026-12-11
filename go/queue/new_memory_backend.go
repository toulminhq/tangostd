//ff:func feature=queue type=util control=sequence
//ff:what newMemoryBackend — memory Backend 를 만든다
package queue

func newMemoryBackend() Backend { return &memoryBackend{} }
