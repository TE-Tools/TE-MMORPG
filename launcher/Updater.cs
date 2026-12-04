using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Runtime.Serialization;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using System.Threading.Tasks;

namespace Portalis.Launcher
{
    [DataContract] public class LocalFile
    {
        [DataMember(Name = "path")] public string Path;
        [DataMember(Name = "size")] public long Size;
        [DataMember(Name = "mtime")] public long MtimeTicks;
        [DataMember(Name = "sha256")] public string Sha256;
    }

    /// <summary>Was der Launcher zuletzt installiert hat (Datei .launcher-stand.json im Spielordner).</summary>
    [DataContract] public class LocalState
    {
        [DataMember(Name = "version")] public string Version;
        [DataMember(Name = "files")] public List<LocalFile> Files = new List<LocalFile>();
    }

    public struct UpdateProgress
    {
        public string Text;
        public double Fraction;   // 0..1, -1 = unbestimmt
    }

    /// <summary>
    /// Bringt den Spielordner auf die Fassung des Servers:
    /// - Datei unverändert (Größe + Änderungszeit wie beim letzten Mal) → wird nicht neu geprüft.
    /// - Sonst Prüfsumme rechnen; nur abweichende Dateien werden geladen (erst als .teil, nach Prüfung umbenannt).
    /// - Dateien der alten Fassung, die es nicht mehr gibt, werden entfernt. Andere Dateien im Ordner
    ///   (z. B. Saved mit Einstellungen und Protokollen) bleiben unberührt.
    /// </summary>
    public class Updater
    {
        readonly Api api;
        readonly string dir;
        string StateFile => Path.Combine(dir, ".launcher-stand.json");

        public Updater(Api api, string installDir) { this.api = api; dir = installDir; }

        public LocalState LoadState()
        {
            try { if (File.Exists(StateFile)) return Json.Read<LocalState>(File.ReadAllText(StateFile, Encoding.UTF8)); } catch { }
            return new LocalState();
        }

        void SaveState(LocalState s) => File.WriteAllText(StateFile, Json.Write(s), new UTF8Encoding(false));

        string Full(string rel)
        {
            var root = Path.GetFullPath(dir).TrimEnd('\\') + "\\";
            var full = Path.GetFullPath(Path.Combine(root, rel.Replace('/', '\\')));
            if (!full.StartsWith(root, StringComparison.OrdinalIgnoreCase)) throw new ApiException("pfad", "Ungültiger Dateipfad in der Liste: " + rel);
            return full;
        }

        static string Sha256File(string file)
        {
            using (var sha = SHA256.Create())
            using (var f = new FileStream(file, FileMode.Open, FileAccess.Read, FileShare.Read, 1 << 20))
                return BitConverter.ToString(sha.ComputeHash(f)).Replace("-", "").ToLowerInvariant();
        }

        public string ExePath(Manifest m) => Full(m.Exe);

        public async Task<Manifest> Run(IProgress<UpdateProgress> progress, CancellationToken ct)
        {
            Directory.CreateDirectory(dir);
            progress.Report(new UpdateProgress { Text = "Hole Dateiliste …", Fraction = -1 });
            var manifest = await api.Manifest(ct);
            var state = LoadState();
            var known = state.Files.ToDictionary(f => f.Path, StringComparer.OrdinalIgnoreCase);
            var next = new LocalState { Version = state.Version };
            var missing = new List<ManifestFile>();

            // 1. Prüfen, was schon da ist
            int i = 0;
            foreach (var e in manifest.Files)
            {
                ct.ThrowIfCancellationRequested();
                i++;
                if (i % 50 == 0) progress.Report(new UpdateProgress { Text = $"Prüfe Dateien … {i}/{manifest.Files.Length}", Fraction = (double)i / manifest.Files.Length });
                var full = Full(e.Path);
                var info = new FileInfo(full);
                if (info.Exists && info.Length == e.Size)
                {
                    var mtime = info.LastWriteTimeUtc.Ticks;
                    string sha = known.TryGetValue(e.Path, out var k) && k.Size == e.Size && k.MtimeTicks == mtime ? k.Sha256 : null;
                    if (sha == null)
                    {
                        progress.Report(new UpdateProgress { Text = "Prüfe " + Path.GetFileName(e.Path) + " …", Fraction = (double)i / manifest.Files.Length });
                        sha = await Task.Run(() => Sha256File(full), ct);
                    }
                    if (string.Equals(sha, e.Sha256, StringComparison.OrdinalIgnoreCase))
                    {
                        next.Files.Add(new LocalFile { Path = e.Path, Size = e.Size, MtimeTicks = mtime, Sha256 = e.Sha256 });
                        continue;
                    }
                }
                missing.Add(e);
            }

            // 2. Fehlende und geänderte Dateien laden
            long total = missing.Sum(f => f.Size), done = 0;
            var watch = System.Diagnostics.Stopwatch.StartNew();
            int n = 0;
            foreach (var e in missing)
            {
                ct.ThrowIfCancellationRequested();
                n++;
                var full = Full(e.Path);
                Directory.CreateDirectory(Path.GetDirectoryName(full));
                var part = full + ".teil";
                using (var sha = SHA256.Create())
                {
                    using (var f = new FileStream(part, FileMode.Create, FileAccess.Write, FileShare.None, 1 << 20, true))
                    using (var hashing = new CryptoStream(f, sha, CryptoStreamMode.Write))
                    {
                        long lastReport = 0;
                        await api.Download(e.Path, hashing, b =>
                        {
                            done += b;
                            if (done - lastReport > (1 << 20) || done == total)
                            {
                                lastReport = done;
                                var secs = Math.Max(0.5, watch.Elapsed.TotalSeconds);
                                var speed = done / secs;
                                progress.Report(new UpdateProgress
                                {
                                    Text = $"Lade {n}/{missing.Count}: {Path.GetFileName(e.Path)} – {Mb(done)} von {Mb(total)} ({Mb((long)speed)}/s)",
                                    Fraction = total > 0 ? (double)done / total : 1,
                                });
                            }
                        }, ct);
                        hashing.FlushFinalBlock();
                    }
                    var got = BitConverter.ToString(sha.Hash).Replace("-", "").ToLowerInvariant();
                    if (!string.Equals(got, e.Sha256, StringComparison.OrdinalIgnoreCase))
                    {
                        File.Delete(part);
                        throw new ApiException("pruefsumme", "Die Datei " + e.Path + " kam beschädigt an. Bitte noch einmal versuchen.");
                    }
                }
                if (File.Exists(full)) File.Delete(full);
                File.Move(part, full);
                var info = new FileInfo(full);
                next.Files.Add(new LocalFile { Path = e.Path, Size = e.Size, MtimeTicks = info.LastWriteTimeUtc.Ticks, Sha256 = e.Sha256 });
                // Zwischenstand sichern: bricht der Download ab, muss das Geladene nicht neu geprüft werden
                if (n % 20 == 0) SaveState(Merge(next, state));
            }

            // 3. Dateien der alten Fassung entfernen, die es nicht mehr gibt
            var wanted = new HashSet<string>(manifest.Files.Select(f => f.Path), StringComparer.OrdinalIgnoreCase);
            foreach (var old in state.Files.Where(f => !wanted.Contains(f.Path)))
            {
                try { var full = Full(old.Path); if (File.Exists(full)) File.Delete(full); } catch { }
            }

            next.Version = manifest.Version;
            SaveState(next);
            progress.Report(new UpdateProgress { Text = missing.Count == 0 ? "Spiel ist aktuell." : $"Fertig: {missing.Count} Dateien aktualisiert.", Fraction = 1 });
            return manifest;
        }

        /// <summary>Für den Zwischenstand: Neues + bisher Bekanntes (damit „Entfernen“ später noch alles kennt).</summary>
        static LocalState Merge(LocalState next, LocalState old)
        {
            var m = new LocalState { Version = old.Version };
            var have = new HashSet<string>(next.Files.Select(f => f.Path), StringComparer.OrdinalIgnoreCase);
            m.Files.AddRange(next.Files);
            m.Files.AddRange(old.Files.Where(f => !have.Contains(f.Path)));
            return m;
        }

        public static string Mb(long bytes) =>
            bytes >= 1L << 30 ? (bytes / (double)(1L << 30)).ToString("0.0") + " GB" : (bytes / (double)(1 << 20)).ToString("0") + " MB";
    }
}
