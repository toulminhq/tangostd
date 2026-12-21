import { fileURLToPath } from "node:url";
import { defineConfig } from "vitest/config";

// During development tangine is read from the local checkout's source
// (~/6-github/tangine/tangine/ts), so it need not be built first.
export default defineConfig({
  resolve: { alias: { tangine: fileURLToPath(new URL("../../tangine/ts/src/index.ts", import.meta.url)) } },
  test: { globals: true },
});
