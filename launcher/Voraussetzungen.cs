using System;
using System.ComponentModel;
using System.Diagnostics;
using System.IO;
using System.Net.Http;
using System.Threading;
using System.Threading.Tasks;

namespace Portalis.Launcher
{
    /// <summary>
    /// Prüft vor dem Spielstart, ob die Microsoft-C++-Laufzeit (Visual C++ x64) in der nötigen Fassung da ist.
    /// Unreal 5.8 braucht mindestens 14.50 – ältere „2015–2022“-Pakete reichen nicht, auch wenn sie installiert sind.
    /// Fehlt sie, installiert der Launcher sie selbst (Windows fragt einmal nach Admin-Rechten) und prüft danach nochmal.
    /// Installationsdatei: aus der Spielfassung (Voraussetzungen\vc_redist.x64.exe), neben dem Launcher,
    /// oder als letzte Möglichkeit direkt von Microsoft geladen.
    /// </summary>
    public static class Voraussetzungen
    {
        public static readonly Version Mindestens = new Version(14, 50, 0, 0);
        static readonly string[] Dateien = { "msvcp140.dll", "vcruntime140.dll", "vcruntime140_1.dll" };
        const string MicrosoftUrl = "https://aka.ms/vc14/vc_redist.x64.exe";

        static string System64 => Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Windows),
            Environment.Is64BitProcess ? "System32" : "Sysnative");

        /// <summary>null = alles in Ordnung, sonst Beschreibung, was fehlt.</summary>
        public static string Pruefen()
        {
            foreach (var name in Dateien)
            {
                var pfad = Path.Combine(System64, name);
                if (!File.Exists(pfad)) return $"{name} fehlt";
                var v = FileVersionInfo.GetVersionInfo(pfad);
                var fassung = new Version(v.FileMajorPart, v.FileMinorPart, v.FileBuildPart, v.FilePrivatePart);
                if (fassung < Mindestens) return $"{name} ist zu alt ({fassung}, nötig ab {Mindestens.Major}.{Mindestens.Minor})";
            }
            return null;
        }

        /// <summary>Prüft und installiert bei Bedarf. Gibt null zurück, wenn alles da ist, sonst eine Fehlermeldung für Thomas.</summary>
        public static async Task<string> SicherstellenAsync(string installDir, IProgress<UpdateProgress> progress, CancellationToken ct)
        {
            var fehlt = Pruefen();
            if (fehlt == null) return null;

            progress.Report(new UpdateProgress { Text = $"Microsoft-C++-Laufzeit wird eingerichtet ({fehlt}) …", Fraction = -1 });
            var setup = FindeSetup(installDir) ?? await LadeVonMicrosoft(ct);
            if (setup == null)
                return "Die Microsoft-C++-Laufzeit fehlt und konnte nicht geladen werden. Bitte Internet prüfen und nochmal auf Spielen klicken.";

            int code;
            try
            {
                var psi = new ProcessStartInfo(setup, "/install /quiet /norestart") { UseShellExecute = true, Verb = "runas" };
                using (var p = Process.Start(psi))
                {
                    await Task.Run(() => p.WaitForExit(), ct);
                    code = p.ExitCode;
                }
            }
            catch (Win32Exception)
            {
                return "Für die Microsoft-C++-Laufzeit braucht Windows einmal die Erlaubnis (Ja klicken). Bitte nochmal auf Spielen klicken.";
            }

            // 0 = fertig, 1638 = neuere Fassung schon da, 3010 = fertig, Neustart empfohlen
            fehlt = Pruefen();
            if (fehlt == null) return null;
            if (code == 3010)
                return "Die Microsoft-C++-Laufzeit ist installiert, Windows braucht aber einen Neustart. Bitte den PC neu starten.";
            return $"Die Microsoft-C++-Laufzeit konnte nicht eingerichtet werden ({fehlt}, Code {code}). " +
                   "Bitte den PC neu starten und nochmal versuchen.";
        }

        static string FindeSetup(string installDir)
        {
            foreach (var pfad in new[] {
                Path.Combine(installDir, "Voraussetzungen", "vc_redist.x64.exe"),
                Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "vc_redist.x64.exe") })
            {
                if (!File.Exists(pfad)) continue;
                var v = FileVersionInfo.GetVersionInfo(pfad);
                if (new Version(v.FileMajorPart, v.FileMinorPart, v.FileBuildPart, v.FilePrivatePart) >= Mindestens) return pfad;
            }
            return null;
        }

        static async Task<string> LadeVonMicrosoft(CancellationToken ct)
        {
            try
            {
                var ziel = Path.Combine(Path.GetTempPath(), "Portalis-vc_redist.x64.exe");
                using (var http = new HttpClient { Timeout = TimeSpan.FromMinutes(5) })
                using (var antwort = await http.GetAsync(MicrosoftUrl, HttpCompletionOption.ResponseHeadersRead, ct))
                {
                    antwort.EnsureSuccessStatusCode();
                    using (var datei = File.Create(ziel)) await antwort.Content.CopyToAsync(datei);
                }
                return ziel;
            }
            catch (OperationCanceledException) { throw; }
            catch { return null; }
        }
    }
}
