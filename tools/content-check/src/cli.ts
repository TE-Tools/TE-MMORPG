/** Aufruf: npm run check  →  prüft content-data/ und meldet Fehler und Warnungen. */
import { resolve } from "node:path";
import { loadContent } from "./load.js";
import { checkContent } from "./check.js";

const root = resolve(process.argv[2] ?? "../../content-data");
const loaded = loadContent(root);
const problems = [...loaded.problems, ...checkContent(loaded)];

const counts = Object.entries(loaded.content).map(([k, v]) => `${k}: ${v.length}`).join(", ");
console.log(`Inhalte in ${root}\n  ${counts}\n`);

for (const p of problems) console.log(`${p.level === "fehler" ? "FEHLER " : "Warnung"}  ${p.file ?? "-"}  ${p.message}`);
const errors = problems.filter((p) => p.level === "fehler").length;
const warnings = problems.length - errors;
console.log(`\n${errors} Fehler, ${warnings} Warnungen`);
if (errors === 0) console.log("ALLES OK");
process.exit(errors ? 1 : 0);
