/**
 * defaultBaseURL is Google's tokeninfo host; maxTokenLen bounds the ID token
 * accepted before any request (bytes); maxBodyLen bounds the tokeninfo
 * answer read (bytes); requestTimeout bounds one tokeninfo call (ms).
 */
export const defaultBaseURL = "https://oauth2.googleapis.com";
export const maxTokenLen = 4096;
export const maxBodyLen = 1 << 20;
export const requestTimeout = 5_000;
