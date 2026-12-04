using System;
using System.IO;
using System.Net;
using System.Net.Http;
using System.Runtime.Serialization;
using System.Runtime.Serialization.Json;
using System.Text;
using System.Threading;
using System.Threading.Tasks;

namespace Portalis.Launcher
{
    // --- Antworten des Servers (backend/src/modules/launcher und /auth) ---

    [DataContract] public class Maintenance { [DataMember(Name = "active")] public bool Active; [DataMember(Name = "title")] public string Title; [DataMember(Name = "text")] public string Text; }

    [DataContract] public class LauncherInfo
    {
        [DataMember(Name = "serverVersion")] public string ServerVersion;
        [DataMember(Name = "gameVersion")] public string GameVersion;
        [DataMember(Name = "totalSize")] public long TotalSize;
        [DataMember(Name = "maintenance")] public Maintenance Maintenance;
    }

    [DataContract] public class NewsItem
    {
        [DataMember(Name = "id")] public string Id { get; set; }
        [DataMember(Name = "kind")] public string Kind { get; set; }
        [DataMember(Name = "title")] public string Title { get; set; }
        [DataMember(Name = "date")] public string Date { get; set; }
        [DataMember(Name = "text")] public string Text { get; set; }
        [DataMember(Name = "active")] public bool? Active { get; set; }

        public string KindLabel =>
            Kind == "patch" ? "PATCH" : Kind == "wartung" ? "WARTUNG" : Kind == "event" ? "EVENT" : "NEUIGKEIT";
        public string DateLabel => DateTime.TryParse(Date, out var d) ? d.ToString("dd.MM.yyyy") : Date;
    }

    [DataContract] public class NewsList { [DataMember(Name = "items")] public NewsItem[] Items; }

    [DataContract] public class ManifestFile
    {
        [DataMember(Name = "path")] public string Path;
        [DataMember(Name = "size")] public long Size;
        [DataMember(Name = "sha256")] public string Sha256;
    }

    [DataContract] public class Manifest
    {
        [DataMember(Name = "version")] public string Version;
        [DataMember(Name = "exe")] public string Exe;
        [DataMember(Name = "totalSize")] public long TotalSize;
        [DataMember(Name = "files")] public ManifestFile[] Files;
    }

    [DataContract] public class TokenPair
    {
        [DataMember(Name = "accessToken")] public string AccessToken;
        [DataMember(Name = "refreshToken")] public string RefreshToken;
        [DataMember(Name = "expiresIn")] public int ExpiresIn;
    }

    [DataContract] class ErrorBody { [DataMember(Name = "error")] public string Error = null; }

    [DataContract] class LoginBody { [DataMember(Name = "username")] public string Username; [DataMember(Name = "password")] public string Password; }
    [DataContract] class RegisterBody
    {
        [DataMember(Name = "username")] public string Username;
        [DataMember(Name = "email")] public string Email;
        [DataMember(Name = "password")] public string Password;
    }
    [DataContract] class RefreshBody { [DataMember(Name = "refreshToken")] public string RefreshToken; }

    /// <summary>Fehler mit einer Meldung, die man Spielern zeigen kann.</summary>
    public class ApiException : Exception
    {
        public readonly string Code;
        public ApiException(string code, string message) : base(message) { Code = code; }
    }

    public static class Json
    {
        public static T Read<T>(Stream s) => (T)new DataContractJsonSerializer(typeof(T)).ReadObject(s);
        public static T Read<T>(string s) { using (var m = new MemoryStream(Encoding.UTF8.GetBytes(s))) return Read<T>(m); }
        public static string Write<T>(T value)
        {
            using (var m = new MemoryStream())
            {
                new DataContractJsonSerializer(typeof(T)).WriteObject(m, value);
                return Encoding.UTF8.GetString(m.ToArray());
            }
        }
    }

    /// <summary>Verbindung zum Portalis-Server (öffentliche API, Standard-Port 8080).</summary>
    public class Api
    {
        public readonly Uri Base;
        readonly HttpClient http;

        public Api(string server)
        {
            if (!server.Contains("://")) server = "http://" + server;
            Base = new Uri(server.TrimEnd('/') + "/");
            http = new HttpClient { Timeout = Timeout.InfiniteTimeSpan };
            http.DefaultRequestHeaders.UserAgent.ParseAdd("Portalis-Launcher/0.1");
        }

        static string Message(string code)
        {
            switch (code)
            {
                case "falsche_daten": return "Name oder Passwort stimmt nicht.";
                case "gesperrt": return "Dieses Konto ist gesperrt.";
                case "name_vergeben": return "Dieser Name ist schon vergeben.";
                case "email_vergeben": return "Diese E-Mail-Adresse ist schon registriert.";
                case "zu_viele_versuche": return "Zu viele Versuche. Bitte kurz warten.";
                case "ungueltige_eingabe": return "Bitte die Eingaben prüfen: Name 3–20 Zeichen (Buchstaben, Ziffern, _), Passwort mindestens 10 Zeichen, gültige E-Mail.";
                case "token_ungueltig": return "Die Anmeldung ist abgelaufen. Bitte neu anmelden.";
                case "keine_fassung": return "Auf dem Server liegt noch keine Spielfassung.";
                default: return "Der Server meldet einen Fehler (" + code + ").";
            }
        }

        async Task<T> Send<T>(HttpMethod method, string path, string jsonBody, CancellationToken ct, int timeoutSeconds = 15)
        {
            using (var cts = CancellationTokenSource.CreateLinkedTokenSource(ct))
            {
                cts.CancelAfter(TimeSpan.FromSeconds(timeoutSeconds));
                var req = new HttpRequestMessage(method, new Uri(Base, path));
                if (jsonBody != null) req.Content = new StringContent(jsonBody, Encoding.UTF8, "application/json");
                HttpResponseMessage res;
                try { res = await http.SendAsync(req, cts.Token).ConfigureAwait(false); }
                catch (Exception e) when (e is HttpRequestException || e is TaskCanceledException)
                {
                    if (ct.IsCancellationRequested) throw new OperationCanceledException();
                    throw new ApiException("offline", "Der Server ist nicht erreichbar.");
                }
                using (res)
                {
                    var text = await res.Content.ReadAsStringAsync().ConfigureAwait(false);
                    if (!res.IsSuccessStatusCode)
                    {
                        string code = "http_" + (int)res.StatusCode;
                        try { code = Json.Read<ErrorBody>(text).Error ?? code; } catch { }
                        throw new ApiException(code, Message(code));
                    }
                    return typeof(T) == typeof(object) ? default(T) : Json.Read<T>(text);
                }
            }
        }

        public Task<LauncherInfo> Info(CancellationToken ct = default) => Send<LauncherInfo>(HttpMethod.Get, "launcher/info", null, ct, 6);
        public Task<NewsList> News(CancellationToken ct = default) => Send<NewsList>(HttpMethod.Get, "launcher/news", null, ct);
        public Task<Manifest> Manifest(CancellationToken ct = default) => Send<Manifest>(HttpMethod.Get, "launcher/manifest", null, ct, 60);

        public Task<TokenPair> Login(string user, string password) =>
            Send<TokenPair>(HttpMethod.Post, "auth/login", Json.Write(new LoginBody { Username = user, Password = password }), default);
        public Task<object> Register(string user, string email, string password) =>
            Send<object>(HttpMethod.Post, "auth/register", Json.Write(new RegisterBody { Username = user, Email = email, Password = password }), default);
        public Task<TokenPair> Refresh(string refreshToken) =>
            Send<TokenPair>(HttpMethod.Post, "auth/refresh", Json.Write(new RefreshBody { RefreshToken = refreshToken }), default);
        public Task<object> Logout(string refreshToken) =>
            Send<object>(HttpMethod.Post, "auth/logout", Json.Write(new RefreshBody { RefreshToken = refreshToken }), default);

        /// <summary>Lädt eine Datei der Liste; meldet jeden gelesenen Block an onBytes.</summary>
        public async Task Download(string path, Stream target, Action<int> onBytes, CancellationToken ct)
        {
            var parts = path.Split('/');
            for (int i = 0; i < parts.Length; i++) parts[i] = Uri.EscapeDataString(parts[i]);
            var uri = new Uri(Base, "launcher/files/" + string.Join("/", parts));
            HttpResponseMessage res;
            try { res = await http.GetAsync(uri, HttpCompletionOption.ResponseHeadersRead, ct).ConfigureAwait(false); }
            catch (HttpRequestException) { throw new ApiException("offline", "Die Verbindung zum Server ist abgebrochen."); }
            using (res)
            {
                if (res.StatusCode == HttpStatusCode.NotFound)
                    throw new ApiException("nicht_gefunden", "Datei fehlt auf dem Server: " + path + ". Vielleicht wurde gerade eine neue Fassung freigegeben – bitte noch einmal versuchen.");
                if (!res.IsSuccessStatusCode) throw new ApiException("http_" + (int)res.StatusCode, "Download fehlgeschlagen (" + (int)res.StatusCode + ").");
                using (var src = await res.Content.ReadAsStreamAsync().ConfigureAwait(false))
                {
                    var buf = new byte[1 << 16];
                    int n;
                    while ((n = await src.ReadAsync(buf, 0, buf.Length, ct).ConfigureAwait(false)) > 0)
                    {
                        await target.WriteAsync(buf, 0, n, ct).ConfigureAwait(false);
                        onBytes(n);
                    }
                }
            }
        }
    }
}
