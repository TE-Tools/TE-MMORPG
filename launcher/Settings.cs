using System;
using System.IO;
using System.Runtime.Serialization;
using System.Security.Cryptography;
using System.Text;

namespace Portalis.Launcher
{
    /// <summary>
    /// Einstellungen in %AppData%\Portalis\launcher.json.
    /// Die Serveradresse kommt beim ersten Start aus server.txt neben der Launcher-Datei (so kann Thomas
    /// den Launcher mit seiner Adresse weitergeben), sonst localhost:8080.
    /// Der Anmeldeschlüssel (Refresh-Token) ist mit Windows (DPAPI) verschlüsselt – nur dieses Windows-Konto kann ihn lesen.
    /// </summary>
    [DataContract]
    public class Settings
    {
        [DataMember(Name = "server")] public string Server;
        [DataMember(Name = "installDir")] public string InstallDir;
        [DataMember(Name = "username")] public string Username;
        [DataMember(Name = "refresh")] public string RefreshProtected;
        /// <summary>true, sobald der Spieler Server und Spielordner selbst bestätigt hat (Fenster beim ersten Start).</summary>
        [DataMember(Name = "eingerichtet")] public bool Eingerichtet;

        static string Dir => Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "Portalis");
        static string File => Path.Combine(Dir, "launcher.json");

        public static Settings Load()
        {
            Settings s = null;
            try { if (System.IO.File.Exists(File)) s = Json.Read<Settings>(System.IO.File.ReadAllText(File, Encoding.UTF8)); } catch { }
            s = s ?? new Settings();
            var serverTxt = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "server.txt");
            if (string.IsNullOrWhiteSpace(s.Server) && System.IO.File.Exists(serverTxt))
                s.Server = System.IO.File.ReadAllText(serverTxt).Trim();
            if (string.IsNullOrWhiteSpace(s.Server)) s.Server = "localhost:8080";
            if (string.IsNullOrWhiteSpace(s.InstallDir))
                s.InstallDir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Portalis", "Spiel");
            return s;
        }

        public void Save()
        {
            Directory.CreateDirectory(Dir);
            System.IO.File.WriteAllText(File, Json.Write(this), new UTF8Encoding(false));
        }

        public string RefreshToken
        {
            get
            {
                if (string.IsNullOrEmpty(RefreshProtected)) return null;
                try { return Encoding.UTF8.GetString(ProtectedData.Unprotect(Convert.FromBase64String(RefreshProtected), null, DataProtectionScope.CurrentUser)); }
                catch { return null; }
            }
            set
            {
                RefreshProtected = string.IsNullOrEmpty(value) ? null
                    : Convert.ToBase64String(ProtectedData.Protect(Encoding.UTF8.GetBytes(value), null, DataProtectionScope.CurrentUser));
            }
        }
    }
}
