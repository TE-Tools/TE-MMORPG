using System;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Runtime.CompilerServices;
using System.Threading.Tasks;
using System.Windows.Controls;

namespace Portalis.Launcher
{
    /// <summary>
    /// Website im Launcher (Thomas 05.12.): eingebauter Edge-Browser (WebView2). Die beiden WebView2-DLLs und der kleine
    /// Lader stecken als Ressource in der .exe, damit der Launcher eine einzelne Datei bleibt. Der Browser selbst
    /// („WebView2-Runtime“) gehört zu Windows 10/11; fehlt er, zeigt der Reiter einen Knopf zum Öffnen im normalen Browser.
    /// </summary>
    internal static class WebView2Host
    {
        private static readonly string Root = Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Portalis-Launcher");
        private static readonly string LoaderDir = Path.Combine(Root, "webview2");
        private static bool loaderSet;

        /// <summary>Früh beim Start aufrufen: lädt die WebView2-DLLs aus der .exe, wenn sie gebraucht werden.</summary>
        public static void Register()
        {
            AppDomain.CurrentDomain.AssemblyResolve += (s, e) =>
            {
                string name = new AssemblyName(e.Name).Name;
                using (Stream st = Assembly.GetExecutingAssembly().GetManifestResourceStream("wv2." + name + ".dll"))
                {
                    if (st == null)
                    {
                        return null;
                    }
                    byte[] bytes = new byte[st.Length];
                    int read = 0;
                    while (read < bytes.Length)
                    {
                        read += st.Read(bytes, read, bytes.Length - read);
                    }
                    return Assembly.Load(bytes);
                }
            };
        }

        /// <summary>Zeigt die Seite im Rahmen <paramref name="host"/>. Wirft eine Ausnahme, wenn kein WebView2 da ist.</summary>
        public static Task ShowAsync(Decorator host, string url)
        {
            Directory.CreateDirectory(LoaderDir);
            string res = Environment.Is64BitProcess ? "wv2.x64.WebView2Loader.dll" : "wv2.x86.WebView2Loader.dll";
            string target = Path.Combine(LoaderDir, "WebView2Loader.dll");
            try
            {
                using (Stream st = Assembly.GetExecutingAssembly().GetManifestResourceStream(res))
                using (FileStream fs = File.Create(target))
                {
                    st.CopyTo(fs);
                }
            }
            catch (IOException)
            {
                // Datei wird gerade von einem zweiten Launcher benutzt – die vorhandene reicht
            }
            return Build(host, url);
        }

        [MethodImpl(MethodImplOptions.NoInlining)]
        private static async Task Build(Decorator host, string url)
        {
            if (!loaderSet)
            {
                Microsoft.Web.WebView2.Core.CoreWebView2Environment.SetLoaderDllFolderPath(LoaderDir);
                loaderSet = true;
            }
            // Wirft WebView2RuntimeNotFoundException, wenn der Edge-Baustein fehlt
            Microsoft.Web.WebView2.Core.CoreWebView2Environment.GetAvailableBrowserVersionString();
            var env = await Microsoft.Web.WebView2.Core.CoreWebView2Environment.CreateAsync(null, Path.Combine(Root, "WebView2-Daten"));
            var view = new Microsoft.Web.WebView2.Wpf.WebView2();
            host.Child = view;
            await view.EnsureCoreWebView2Async(env);
            // Links, die ein neues Fenster wollen (z. B. Impressum extern), im normalen Browser öffnen
            view.CoreWebView2.NewWindowRequested += (s, e) =>
            {
                e.Handled = true;
                try { Process.Start(new ProcessStartInfo(e.Uri) { UseShellExecute = true }); } catch { }
            };
            view.CoreWebView2.Navigate(url);
        }
    }
}
