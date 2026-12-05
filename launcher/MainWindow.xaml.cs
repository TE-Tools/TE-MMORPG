using System;
using System.Diagnostics;
using System.IO;
using System.Threading;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Threading;

namespace Portalis.Launcher
{
    /// <summary>
    /// Hauptfenster: Neuigkeiten, Anmelden/Registrieren, Serverzustand, Aktualisieren und „Spielen“.
    /// Ablauf beim Klick auf „Spielen“: Dateien prüfen und nur Geändertes laden → frische Anmeldung holen →
    /// Spiel starten (Server und Anmeldung gehen über Startargument bzw. Umgebungsvariable an das Spiel).
    /// </summary>
    public partial class MainWindow : Window
    {
        readonly Settings settings = Settings.Load();
        Api api;
        LauncherInfo info;
        TokenPair tokens;
        string username;
        bool registerMode;
        CancellationTokenSource updateCts;
        readonly DispatcherTimer poll = new DispatcherTimer { Interval = TimeSpan.FromSeconds(60) };

        public MainWindow()
        {
            InitializeComponent();
            UserBox.Text = settings.Username ?? "";
            if (Array.IndexOf(Environment.GetCommandLineArgs(), "--website") > 0)
            {
                Loaded += (s, e) => TabWeb_Click(null, null);   // Test/Verknüpfung: gleich mit der Website starten
            }
            poll.Tick += async (s, e) => { if (updateCts == null) await CheckServer(); };
            Loaded += async (s, e) =>
            {
                // Beim ersten Start wählt der Spieler selbst Server und Spielordner
                if (!settings.Eingerichtet && !Einrichten(true)) { Close(); return; }
                await Connect();
            };
        }

        class VoraussetzungFehlt : Exception { public VoraussetzungFehlt(string m) : base(m) { } }

        Updater MakeUpdater() => new Updater(api, settings.InstallDir);

        // ---------------- Server ----------------

        async Task Connect()
        {
            api = new Api(settings.Server);
            tokens = null;
            ShowAccount();
            await CheckServer();
            if (info != null)
            {
                try { NewsList.ItemsSource = (await api.News()).Items; } catch { }
                var stored = settings.RefreshToken;
                if (stored != null)
                {
                    try { await RefreshLogin(stored); }
                    catch (ApiException e) when (e.Code != "offline") { settings.RefreshToken = null; settings.Save(); }
                    catch { }
                }
            }
            poll.Start();
            UpdateButton();
        }

        async Task CheckServer()
        {
            try
            {
                info = await api.Info();
                var w = info.Maintenance != null && info.Maintenance.Active ? $" · Wartung: {info.Maintenance.Title}" : "";
                ServerState.Text = $"Server {api.Base.Authority} erreichbar · Spielfassung {info.GameVersion ?? "–"}{w}";
            }
            catch (Exception)
            {
                info = null;
                ServerState.Text = $"Server {api.Base.Authority} nicht erreichbar. Ist der Server-PC an?";
            }
            UpdateButton();
        }

        void UpdateButton()
        {
            if (updateCts != null) { PlayButton.Content = "Abbrechen"; PlayButton.IsEnabled = true; return; }
            PlayButton.IsEnabled = false;
            if (info == null) { PlayButton.Content = "Offline"; SetText("Keine Verbindung zum Server."); return; }
            if (info.Maintenance != null && info.Maintenance.Active)
            {
                PlayButton.Content = "Wartung";
                SetText(info.Maintenance.Title + ": " + info.Maintenance.Text);
                return;
            }
            if (info.GameVersion == null) { PlayButton.Content = "Keine Fassung"; SetText("Auf dem Server liegt noch keine Spielfassung."); return; }
            var local = MakeUpdater().LoadState();
            bool installed = local.Version != null;
            bool current = local.Version == info.GameVersion;
            PlayButton.Content = !installed ? "Installieren" : current ? "Spielen" : "Aktualisieren";
            if (tokens == null) { SetText("Bitte anmelden."); return; }
            PlayButton.IsEnabled = true;
            SetText(!installed ? $"Portalis ist noch nicht installiert ({Updater.Mb(info.TotalSize)})."
                  : current ? $"Fassung {local.Version} ist installiert."
                  : $"Neue Fassung {info.GameVersion} verfügbar (installiert: {local.Version}).");
        }

        void SetText(string text) { if (updateCts == null) ProgressText.Text = text; }

        // ---------------- Konto ----------------

        async Task RefreshLogin(string refreshToken)
        {
            tokens = await api.Refresh(refreshToken);
            // Der Server gibt bei jedem Erneuern einen neuen Schlüssel aus – der alte gilt danach nicht mehr
            settings.RefreshToken = tokens.RefreshToken;
            settings.Save();
            username = settings.Username;
            ShowAccount();
        }

        void ShowAccount()
        {
            bool inside = tokens != null;
            LoginPanel.Visibility = inside ? Visibility.Collapsed : Visibility.Visible;
            AccountPanel.Visibility = inside ? Visibility.Visible : Visibility.Collapsed;
            AccountName.Text = username ?? "";
            UpdateButton();
        }

        void ToggleMode_Click(object sender, RoutedEventArgs e)
        {
            registerMode = !registerMode;
            EmailRow.Visibility = Pass2Row.Visibility = registerMode ? Visibility.Visible : Visibility.Collapsed;
            LoginTitle.Text = registerMode ? "Neues Konto" : "Anmelden";
            LoginButton.Content = registerMode ? "Konto anlegen" : "Anmelden";
            ((System.Windows.Documents.Run)ModeLink.Inlines.FirstInline).Text = registerMode ? "Ich habe schon ein Konto" : "Neues Konto anlegen";
            LoginMessage.Text = "";
        }

        void PassBox_KeyDown(object sender, KeyEventArgs e) { if (e.Key == Key.Enter && !registerMode) Login_Click(sender, e); }

        async void Login_Click(object sender, RoutedEventArgs e)
        {
            if (info == null) { LoginMessage.Text = "Der Server ist nicht erreichbar."; return; }
            var user = UserBox.Text.Trim();
            var pass = PassBox.Password;
            if (user.Length == 0 || pass.Length == 0) { LoginMessage.Text = "Bitte Kontoname und Passwort eingeben."; return; }
            LoginButton.IsEnabled = false;
            LoginMessage.Text = "";
            try
            {
                if (registerMode)
                {
                    if (pass != Pass2Box.Password) { LoginMessage.Text = "Die beiden Passwörter sind verschieden."; return; }
                    await api.Register(user, EmailBox.Text.Trim(), pass);
                    ToggleMode_Click(sender, e);
                }
                var t = await api.Login(user, pass);
                tokens = t;
                username = user;
                settings.Username = user;
                settings.RefreshToken = t.RefreshToken;
                settings.Save();
                PassBox.Password = Pass2Box.Password = "";
                ShowAccount();
            }
            catch (ApiException ex) { LoginMessage.Text = ex.Message; }
            catch (Exception ex) { LoginMessage.Text = "Fehler: " + ex.Message; }
            finally { LoginButton.IsEnabled = true; }
        }

        async void Logout_Click(object sender, RoutedEventArgs e)
        {
            var stored = settings.RefreshToken;
            tokens = null;
            settings.RefreshToken = null;
            settings.Save();
            ShowAccount();
            if (stored != null) { try { await api.Logout(stored); } catch { } }
        }

        // ---------------- Aktualisieren und Spielen ----------------

        async void Play_Click(object sender, RoutedEventArgs e)
        {
            if (updateCts != null) { updateCts.Cancel(); return; }
            updateCts = new CancellationTokenSource();
            UpdateButton();
            var progress = new Progress<UpdateProgress>(p =>
            {
                ProgressText.Text = p.Text;
                Progress.IsIndeterminate = p.Fraction < 0;
                if (p.Fraction >= 0) Progress.Value = p.Fraction;
            });
            bool start = false;
            Manifest manifest = null;
            var updater = MakeUpdater();
            try
            {
                manifest = await updater.Run(progress, updateCts.Token);
                // Microsoft-C++-Laufzeit prüfen und bei Bedarf selbst installieren
                var fehler = await Voraussetzungen.SicherstellenAsync(settings.InstallDir, progress, updateCts.Token);
                if (fehler != null) throw new VoraussetzungFehlt(fehler);
                // Kurz vor dem Start eine frische Anmeldung holen (der Zugangsschlüssel gilt nur kurze Zeit)
                await RefreshLogin(settings.RefreshToken ?? tokens.RefreshToken);
                start = true;
            }
            catch (OperationCanceledException) { ProgressText.Text = "Abgebrochen. Beim nächsten Mal geht es dort weiter."; }
            catch (ApiException ex)
            {
                ProgressText.Text = ex.Message;
                if (ex.Code == "token_ungueltig") { tokens = null; settings.RefreshToken = null; settings.Save(); ShowAccount(); }
            }
            catch (VoraussetzungFehlt ex) { ProgressText.Text = ex.Message; MessageBox.Show(this, ex.Message, "Portalis", MessageBoxButton.OK, MessageBoxImage.Warning); }
            catch (IOException ex) { ProgressText.Text = "Datei-Fehler: " + ex.Message + " (Läuft das Spiel noch?)"; }
            catch (Exception ex) { ProgressText.Text = "Fehler: " + ex.Message; }
            finally
            {
                updateCts = null;
                Progress.IsIndeterminate = false;
                PlayButton.IsEnabled = true;
            }
            await CheckServer();
            if (!start) return;
            StartGame(updater.ExePath(manifest));
        }

        void StartGame(string exe)
        {
            try
            {
                var psi = new ProcessStartInfo(exe, $"-PortalisServer={api.Base.GetLeftPart(UriPartial.Authority)} -PortalisKonto={username}")
                {
                    UseShellExecute = false,
                    WorkingDirectory = Path.GetDirectoryName(exe),
                };
                // Zugangsschlüssel nicht als Startargument (wäre für andere Programme sichtbar), sondern als Umgebungsvariable
                psi.EnvironmentVariables["PORTALIS_TOKEN"] = tokens.AccessToken;
                Process.Start(psi);
                ProgressText.Text = "Portalis startet …";
                WindowState = WindowState.Minimized;
            }
            catch (Exception ex) { ProgressText.Text = "Spiel konnte nicht starten: " + ex.Message; }
        }

        // ---------------- Kleinkram ----------------

        async void ChangeServer_Click(object sender, RoutedEventArgs e)
        {
            if (updateCts != null) return;   // nicht während des Ladens umstellen
            var alterServer = settings.Server;
            if (!Einrichten(false)) return;
            if (settings.Server != alterServer) { settings.RefreshToken = null; settings.Save(); }   // Anmeldung gilt nur für den alten Server
            await Connect();
        }

        /// <summary>
        /// Fenster „Einstellungen“: Server-Adresse und Spielordner wählt der Spieler selbst.
        /// Gibt true zurück, wenn gespeichert wurde.
        /// </summary>
        bool Einrichten(bool ersterStart)
        {
            var leise = (System.Windows.Media.Brush)FindResource("Leise");
            var serverBox = new TextBox { Text = settings.Server, Margin = new Thickness(0, 4, 0, 4) };
            var ordnerBox = new TextBox { Text = settings.InstallDir, Margin = new Thickness(0, 4, 8, 4) };
            var suchen = new Button { Content = "Durchsuchen …", Style = (Style)FindResource("Knopf"), Width = 130 };
            var ok = new Button { Content = ersterStart ? "Weiter" : "Speichern", Style = (Style)FindResource("Knopf"), IsDefault = true, Width = 120 };
            var abbrechen = new Button { Content = "Abbrechen", Style = (Style)FindResource("Knopf"), IsCancel = true, Width = 120, Margin = new Thickness(10, 0, 0, 0) };
            var meldung = new TextBlock { Foreground = new System.Windows.Media.SolidColorBrush(System.Windows.Media.Color.FromRgb(0xE0, 0x7A, 0x5F)), TextWrapping = TextWrapping.Wrap, Margin = new Thickness(0, 6, 0, 6) };

            var ordnerZeile = new DockPanel();
            DockPanel.SetDock(suchen, Dock.Right);
            ordnerZeile.Children.Add(suchen);
            ordnerZeile.Children.Add(ordnerBox);
            var knoepfe = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Right };
            knoepfe.Children.Add(ok);
            knoepfe.Children.Add(abbrechen);

            var panel = new StackPanel { Margin = new Thickness(18) };
            if (ersterStart)
                panel.Children.Add(new TextBlock { Text = "Willkommen! Bitte zuerst einstellen, mit welchem Server du spielst und wohin das Spiel kommt.", TextWrapping = TextWrapping.Wrap, Margin = new Thickness(0, 0, 0, 12) });
            panel.Children.Add(new TextBlock { Text = "Server-Adresse (z. B. 192.168.178.20:8080 oder meinserver.ddns.net:8080)", TextWrapping = TextWrapping.Wrap });
            panel.Children.Add(serverBox);
            panel.Children.Add(new TextBlock { Text = "Spielordner (dorthin wird Portalis installiert, ca. 3 GB)", TextWrapping = TextWrapping.Wrap, Margin = new Thickness(0, 10, 0, 0) });
            panel.Children.Add(ordnerZeile);
            panel.Children.Add(new TextBlock { Text = "Wechselst du den Ordner, wird das Spiel dort neu geladen. Der alte Ordner bleibt liegen (kannst du selbst löschen).", FontSize = 11, Foreground = leise, TextWrapping = TextWrapping.Wrap });
            panel.Children.Add(meldung);
            panel.Children.Add(knoepfe);

            var w = new Window
            {
                Title = ersterStart ? "Portalis einrichten" : "Einstellungen", Content = panel, Width = 560, SizeToContent = SizeToContent.Height,
                WindowStartupLocation = IsLoaded ? WindowStartupLocation.CenterOwner : WindowStartupLocation.CenterScreen,
                ResizeMode = ResizeMode.NoResize, Background = (System.Windows.Media.Brush)FindResource("Flaeche"),
            };
            if (IsLoaded) w.Owner = this;

            suchen.Click += (s, a) =>
            {
                using (var dlg = new System.Windows.Forms.FolderBrowserDialog
                {
                    Description = "Ordner für Portalis wählen",
                    SelectedPath = Directory.Exists(ordnerBox.Text) ? ordnerBox.Text : "",
                    ShowNewFolderButton = true,
                })
                {
                    if (dlg.ShowDialog() == System.Windows.Forms.DialogResult.OK)
                    {
                        var pfad = dlg.SelectedPath;
                        // In einen leeren oder fremden Ordner nicht direkt hineinkippen, sondern Unterordner „Portalis“ anlegen
                        if (!Path.GetFileName(pfad.TrimEnd('\\')).StartsWith("Portalis", StringComparison.OrdinalIgnoreCase))
                            pfad = Path.Combine(pfad, "Portalis");
                        ordnerBox.Text = pfad;
                    }
                }
            };
            ok.Click += (s, a) =>
            {
                var server = serverBox.Text.Trim();
                if (server.StartsWith("http://", StringComparison.OrdinalIgnoreCase)) server = server.Substring(7);
                server = server.TrimEnd('/');
                var ordner = ordnerBox.Text.Trim();
                if (server.Length == 0) { meldung.Text = "Bitte eine Server-Adresse eingeben."; return; }
                try
                {
                    if (!Path.IsPathRooted(ordner)) throw new IOException("Bitte einen vollständigen Ordner wählen (z. B. D:\\Spiele\\Portalis).");
                    Directory.CreateDirectory(ordner);
                    var probe = Path.Combine(ordner, ".schreibtest");
                    File.WriteAllText(probe, "ok");
                    File.Delete(probe);
                }
                catch (Exception ex) { meldung.Text = "In diesen Ordner kann nicht geschrieben werden: " + ex.Message; return; }
                settings.Server = server;
                settings.InstallDir = ordner;
                settings.Eingerichtet = true;
                settings.Save();
                w.DialogResult = true;
            };
            serverBox.SelectAll();
            serverBox.Focus();
            return w.ShowDialog() == true;
        }

        void OpenFolder_Click(object sender, RoutedEventArgs e)
        {
            Directory.CreateDirectory(settings.InstallDir);
            Process.Start("explorer.exe", settings.InstallDir);
        }

        // Website-Reiter (Thomas 05.12.: „im Launcher auch die Website unterbringen als Seite“)
        const string WebsiteUrl = "https://te-tools.github.io/TE-MMORPG/";
        bool webStarted;

        void SelectTab(bool web)
        {
            NewsPanel.Visibility = web ? Visibility.Collapsed : Visibility.Visible;
            WebPanel.Visibility = web ? Visibility.Visible : Visibility.Collapsed;
            TabNews.Foreground = (System.Windows.Media.Brush)FindResource(web ? "Leise" : "Gold");
            TabWeb.Foreground = (System.Windows.Media.Brush)FindResource(web ? "Gold" : "Leise");
        }

        void TabNews_Click(object sender, MouseButtonEventArgs e) => SelectTab(false);

        async void TabWeb_Click(object sender, MouseButtonEventArgs e)
        {
            SelectTab(true);
            if (webStarted)
            {
                return;
            }
            webStarted = true;
            try
            {
                await WebView2Host.ShowAsync(WebHost, WebsiteUrl);
                WebFallback.Visibility = Visibility.Collapsed;
            }
            catch (Exception ex)
            {
                WebFallbackText.Text = "Die Website kann hier nicht angezeigt werden (Microsoft Edge WebView2 fehlt auf diesem PC). "
                    + "Du kannst sie im normalen Browser öffnen.";
                Debug.WriteLine(ex);
            }
        }

        void OpenWebsite_Click(object sender, RoutedEventArgs e)
        {
            try { Process.Start(new ProcessStartInfo(WebsiteUrl) { UseShellExecute = true }); } catch { }
        }

        string Ask(string title, string question, string value)
        {
            var box = new TextBox { Text = value, Margin = new Thickness(0, 8, 0, 12) };
            var ok = new Button { Content = "OK", Style = (Style)FindResource("Knopf"), IsDefault = true, Width = 90 };
            var panel = new StackPanel { Margin = new Thickness(16) };
            panel.Children.Add(new TextBlock { Text = question, TextWrapping = TextWrapping.Wrap });
            panel.Children.Add(box);
            panel.Children.Add(ok);
            var w = new Window
            {
                Title = title, Content = panel, Owner = this, Width = 440, SizeToContent = SizeToContent.Height,
                WindowStartupLocation = WindowStartupLocation.CenterOwner, ResizeMode = ResizeMode.NoResize,
                Background = (System.Windows.Media.Brush)FindResource("Flaeche"),
            };
            ok.Click += (s, a) => w.DialogResult = true;
            box.SelectAll();
            box.Focus();
            return w.ShowDialog() == true ? box.Text : null;
        }
    }
}
