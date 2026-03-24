using System.Text;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Data;
using System.Windows.Documents;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Navigation;
using System.Windows.Shapes;
using System.Threading;
using System.Threading.Tasks;
using System.Collections.Generic;
using System.Linq;
using Lib_Ballon;
using Lib_Premier;


namespace WpfLanceBallon
{
    /// <summary>
    /// Interaction logic for MainWindow.xaml
    /// </summary>
    public partial class MainWindow : Window
    {
        private List<Thread> threadsBallon = new List<Thread>();
        private List<Thread> threadsPremier = new List<Thread>();
        private List<Thread> tousThreads = new List<Thread>();
        private Dictionary<int, Ballon> ballonWindows = new Dictionary<int, Ballon>();

        public MainWindow()
        {
            InitializeComponent();
        }

        private void BtnLanceBallon_Click(object sender, RoutedEventArgs e)
        {
            Thread tBallon = new Thread(() =>
            {
                Ballon b = new Ballon();    
                int id = Thread.CurrentThread.ManagedThreadId;
                Dispatcher.Invoke(() => { ballonWindows[id] = b; });
                b.Closed += (s, ev) => System.Windows.Threading.Dispatcher.CurrentDispatcher.InvokeShutdown();

                // Si l'application est en pause au lancement, on bloque d'entrée
                b.Loaded += (s, ev) =>
                {
                    if (applicationEnPause)
                    {
                        b.Dispatcher.BeginInvoke(new Action(() => Premier.AppPauseEvent.WaitOne()));
                    }
                };

                b.Show();
                System.Windows.Threading.Dispatcher.Run();
            });
            tBallon.SetApartmentState(ApartmentState.STA);
            tBallon.IsBackground = true;
            tBallon.Start();

            tousThreads.Add(tBallon);
            threadsBallon.Add(tBallon);
            UpdateList();

            Task.Run(() => {
                tBallon.Join();
                Dispatcher.Invoke(() => {
                    tousThreads.Remove(tBallon);
                    threadsBallon.Remove(tBallon);
                    ballonWindows.Remove(tBallon.ManagedThreadId);
                    UpdateList();
                });
            });
        }

        private void BtnLancePremier_Click(object sender, RoutedEventArgs e)
        {
            Thread tPremier = Premier.LancePremier();
            tousThreads.Add(tPremier);
            threadsPremier.Add(tPremier);
            UpdateList();

            Task.Run(() => {
                tPremier.Join();
                Dispatcher.Invoke(() => {
                    tousThreads.Remove(tPremier);
                    threadsPremier.Remove(tPremier);
                    UpdateList();
                });
            });
        }

        private void UpdateList()
        {
            lstThreads.Items.Clear();
            foreach (var t in tousThreads)
            {
                string type = threadsBallon.Contains(t) ? "Ballon" : "Premier";
                lstThreads.Items.Add($"Thread {type} - ID: {t.ManagedThreadId}");
            }
        }

        private void TuerThread(Thread t)
        {
            if (t == null || !t.IsAlive) return;

            if (threadsBallon.Contains(t))
            {
                if (ballonWindows.TryGetValue(t.ManagedThreadId, out var b))
                {
                    b.Dispatcher.InvokeAsync(() => b.Close());
                }
            }
            else if (threadsPremier.Contains(t))
            {
                t.Interrupt();
            }
        }

        private void BtnSupprDernier_Click(object sender, RoutedEventArgs e)
        {
            if (tousThreads.Count > 0)
                TuerThread(tousThreads.Last());
        }

        private void BtnSupprDernierBallon_Click(object sender, RoutedEventArgs e)
        {
            if (threadsBallon.Count > 0)
                TuerThread(threadsBallon.Last());
        }

        private void BtnSupprDernierPremier_Click(object sender, RoutedEventArgs e)
        {
            if (threadsPremier.Count > 0)
                TuerThread(threadsPremier.Last());
        }

        private void BtnSupprTousBallons_Click(object sender, RoutedEventArgs e)
        {
            foreach (var t in threadsBallon.ToList()) TuerThread(t);
        }

        private void BtnSupprTousPremiers_Click(object sender, RoutedEventArgs e)
        {
            foreach (var t in threadsPremier.ToList()) TuerThread(t);
        }

        private void BtnSupprTous_Click(object sender, RoutedEventArgs e)
        {
            foreach (var t in tousThreads.ToList()) TuerThread(t);
        }

        private bool applicationEnPause = false;

        private void MenuPauseRelance_Click(object sender, RoutedEventArgs e)
        {
            applicationEnPause = !applicationEnPause;
            if (applicationEnPause)
            {
                // Bloque les threads Premier
                Premier.AppPauseEvent.Reset();

                // Demande aux threads Ballon de se mettre en attente
                foreach (var b in ballonWindows.Values)
                {
                    if (b != null)
                    {
                        b.Dispatcher.BeginInvoke(new Action(() =>
                        {
                            // Bloque le thread complet de la fenêtre Ballon jusqu'à la relance
                            Premier.AppPauseEvent.WaitOne();
                        }));
                    }
                }
            }
            else
            {
                // Relance / débloque les threads Premier et Ballon
                Premier.AppPauseEvent.Set();
            }
        }

        private void MenuQuit_Click(object sender, RoutedEventArgs e)
        {
            // Nettoyage avant de quitter
            foreach (var t in tousThreads.ToList())
            {
                TuerThread(t);
            }
            Application.Current.Shutdown();
        }
    }
}