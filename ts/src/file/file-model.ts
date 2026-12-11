/** FileModel provides file/object storage operations. */
export interface FileModel {
  upload(key: string, body: string | Uint8Array): Promise<void>;
  download(key: string): Promise<Uint8Array>;
  delete(key: string): Promise<void>;
}
