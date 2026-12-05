using System.Windows;

namespace Portalis.Launcher
{
    public partial class App : Application
    {
        public App()
        {
            WebView2Host.Register();   // Website-Reiter: WebView2-DLLs aus der .exe laden
        }
    }
}
