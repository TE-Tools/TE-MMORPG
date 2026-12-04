// Erstellt manifest.json für den Launcher (E60): jede Datei mit Pfad, Größe und SHA-256.
// Aufruf: node manifest.mjs <Ordner> <Fassung> [Startdatei]
// Der Server (backend/src/modules/launcher) gibt nur Dateien heraus, die hier aufgeführt sind.
import { createHash } from "node:crypto";
import { createReadStream, readdirSync, statSync, writeFileSync } from "node:fs";
import { join, relative, sep } from "node:path";

const [dir, version, exe = "Portalis.exe"] = process.argv.slice(2);
if (!dir || !version) {
  console.error("Aufruf: node manifest.mjs <Ordner> <Fassung> [Startdatei]");
  process.exit(2);
}

// Nicht mitliefern: Debug-Symbole (groß, nur für Entwickler) und Listen, die UE beim Packen schreibt.
const skip = (rel) => rel === "manifest.json" || /\.pdb$/i.test(rel) || /^Manifest_.*\.txt$/i.test(rel);

function* walk(d) {
  for (const e of readdirSync(d, { withFileTypes: true })) {
    const full = join(d, e.name);
    if (e.isDirectory()) yield* walk(full);
    else if (e.isFile()) yield full;
  }
}

const sha256 = (file) =>
  new Promise((ok, fail) => {
    const h = createHash("sha256");
    createReadStream(file).on("data", (b) => h.update(b)).on("end", () => ok(h.digest("hex"))).on("error", fail);
  });

const files = [];
for (const full of walk(dir)) {
  const rel = relative(dir, full).split(sep).join("/");
  if (skip(rel)) continue;
  files.push({ path: rel, size: statSync(full).size, sha256: await sha256(full) });
}
files.sort((a, b) => a.path.localeCompare(b.path));
if (!files.some((f) => f.path === exe)) {
  console.error(`Startdatei ${exe} fehlt im Ordner ${dir}`);
  process.exit(1);
}
const totalSize = files.reduce((s, f) => s + f.size, 0);
const manifest = { version, exe, createdAt: new Date().toISOString(), totalSize, files };
writeFileSync(join(dir, "manifest.json"), JSON.stringify(manifest, null, 1));
console.log(`manifest.json: ${files.length} Dateien, ${(totalSize / 1024 / 1024).toFixed(0)} MB, Fassung ${version}`);
