

namespace Lib_Premier
{
    public class Premier
    {
        public static ManualResetEvent AppPauseEvent = new ManualResetEvent(true);
        private static int compteurThread = 0;

        [STAThread]
        public static Thread LancePremier()
        {
            Console.BackgroundColor = ConsoleColor.Blue;
            Console.SetWindowSize(7,20);  // la taille de la fenêtre

            int idThread = compteurThread++;
            Thread th = new Thread(() => NbPremier(idThread));
            th.Start();
            return th;
        }

        private static void NbPremier(int idThread)
        {
            try
            {
                for (int p = 2; p < 1000000; p++)
                {
                    AppPauseEvent.WaitOne(); // Met le thread en pause si l'événement n'est pas signalé
                    int i = 2;
                    while ((p % i) != 0 && i < Math.Sqrt(p))
                    {
                        i++;
                    }
                    if (i > Math.Sqrt(p))
                        Console.WriteLine($"Thread {idThread} : {p}");
                    Thread.Sleep(50);
                }
            }
            catch (ThreadInterruptedException)
            {
                Console.WriteLine($"Thread {idThread} supprimé.");
            }
        }
    }
}
