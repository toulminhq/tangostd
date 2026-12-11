import { fileURLToPath } from "node:url";
import { defineConfig } from "vitest/config";

// During development toulmin is read from the local checkout's source
// (~/6-github/toulminhq/toulmin/ts), so it need not be built first.
export default defineConfig({
  resolve: { alias: { toulmin: fileURLToPath(new URL("../../toulmin/ts/src/index.ts", import.meta.url)) } },
  test: { globals: true },
});
