import { serve } from "@hono/node-server";
import { createPublicApp } from "./app.js";
import { loadConfig } from "./shared/config.js";

const config = loadConfig();
const app = createPublicApp(config);

serve({ fetch: app.fetch, port: config.publicPort }, (info) => {
  console.log(`Portalis-Backend ${config.version} läuft auf Port ${info.port}`);
});
