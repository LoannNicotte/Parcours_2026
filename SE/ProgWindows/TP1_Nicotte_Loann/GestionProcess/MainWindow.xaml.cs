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
using System.Diagnostics;
using System.IO;

namespace GestionProcess
{

    public partial class MainWindow : Window
    {

        /// Classe pour suivre l'ordre chronologique de création des processus
        private class ProcessInfo
        {
            public Process Processus { get; set; }
            public string Type { get; set; } // "Ballon" ou "Premier"
            public DateTime DateCreation { get; set; }

            public ProcessInfo(Process processus, string type)
            {
                Processus = processus;
                Type = type;
                DateCreation = DateTime.Now;
            }
        }

        // Limite maximale de processus par type
        private const int MAX_PROCESSUS_PAR_TYPE = 5;

        // Listes pour gérer les processus par type
        private List<Process> processusBalloon = new List<Process>();
        private List<Process> processusPremier = new List<Process>();

        // Liste globale pour suivre l'ordre de création de tous les processus
        private List<ProcessInfo> tousLesProcessus = new List<ProcessInfo>();


        public MainWindow()
        {
            InitializeComponent();

            // Initialise l'affichage au démarrage
            MettreAJourCompteurs();
            MettreAJourAffichageProcessus();
        }


        /// Ferme l'application
        private void MenuQuitter_Click(object sender, RoutedEventArgs e)
        {
            Close();
        }

        /// Supprime le dernier processus créé
        private void MenuSupprimerDernier_Click(object sender, RoutedEventArgs e)
        {
            // Nettoie les processus terminés
            tousLesProcessus.RemoveAll(p => p.Processus.HasExited);

            if (tousLesProcessus.Count == 0)
            {
                MessageBox.Show("Aucun processus actif à supprimer.", "Information", 
                                MessageBoxButton.OK, MessageBoxImage.Information);
                return;
            }

            // Récupère et supprime le dernier processus de la liste
            var dernierProcessus = tousLesProcessus.Last();
            SupprimerProcessus(dernierProcessus.Processus, dernierProcessus.Type, "dernier processus");
        }

        /// Supprime le dernier processus Ballon créé
        private void MenuSupprimerDernierBallon_Click(object sender, RoutedEventArgs e)
        {
            NettoyerProcessusTermines(processusBalloon);

            if (processusBalloon.Count == 0)
            {
                MessageBox.Show("Aucun processus Ballon actif à supprimer.", "Information", 
                                MessageBoxButton.OK, MessageBoxImage.Information);
                return;
            }

            // Récupère et supprime le dernier Ballon de la liste
            var dernierBallon = processusBalloon.Last();
            SupprimerProcessus(dernierBallon, "Ballon", "dernier processus Ballon");
        }

        /// Supprime le dernier processus Premier créé
        private void MenuSupprimerDernierPremier_Click(object sender, RoutedEventArgs e)
        {
            NettoyerProcessusTermines(processusPremier);

            if (processusPremier.Count == 0)
            {
                MessageBox.Show("Aucun processus Premier actif à supprimer.", "Information", 
                                MessageBoxButton.OK, MessageBoxImage.Information);
                return;
            }

            // Récupère et supprime le dernier Premier de la liste
            var dernierPremier = processusPremier.Last();
            SupprimerProcessus(dernierPremier, "Premier", "dernier processus Premier");
        }

        /// Supprime tous les processus Ballon actifs
        private void MenuSupprimerTousBallon_Click(object sender, RoutedEventArgs e)
        {
            ArreterTousLesProcessus(processusBalloon, "Ballon/Appli_Ballon.exe");
            MettreAJourCompteurs();
            MettreAJourAffichageProcessus();
        }

        /// Supprime tous les processus Premier actifs

        private void MenuSupprimerTousPremier_Click(object sender, RoutedEventArgs e)
        {
            ArreterTousLesProcessus(processusPremier, "Premier/Appli_Premier.exe");
            MettreAJourCompteurs();
            MettreAJourAffichageProcessus();
        }

        /// Supprime tous les processus actifs (Ballon et Premier)
        private void MenuSupprimerTout_Click(object sender, RoutedEventArgs e)
        {
            ArreterTousLesProcessus(processusBalloon, "Ballon/Appli_Ballon.exe");
            ArreterTousLesProcessus(processusPremier, "Premier/Appli_Premier.exe");
            MettreAJourCompteurs();
            MettreAJourAffichageProcessus();
        }


        /// Lance une nouvelle instance de Ballon.exe
        private void btnLancerBallon_Click(object sender, RoutedEventArgs e)
        {
            LancerProcessus("Ballon/Appli_Ballon.exe", processusBalloon, "Ballon");
        }

        /// Lance une nouvelle instance de Premier.exe
        private void btnLancerPremier_Click(object sender, RoutedEventArgs e)
        {
            LancerProcessus("Premier/Appli_Premier.exe", processusPremier, "Premier");
        }

        /// Arrête tous les processus actifs
        private void btnArreterTout_Click(object sender, RoutedEventArgs e)
        {
            ArreterTousLesProcessus(processusBalloon, "Ballon/Appli_Ballon.exe");
            ArreterTousLesProcessus(processusPremier, "Premier/Appli_Premier.exe");
            MettreAJourCompteurs();
            MettreAJourAffichageProcessus();
        }

        /// Rafraîchit l'affichage des compteurs et des PIDs
        private void btnRafraichir_Click(object sender, RoutedEventArgs e)
        {
            MettreAJourCompteurs();
            MettreAJourAffichageProcessus();
        }

        /// Lance un nouveau processus avec vérifications de la limite et de l'existence du fichier
        private void LancerProcessus(string nomFichier, List<Process> listeProcessus, string typeProcessus)
        {
            try
            {
                // Nettoie les processus qui se sont terminés
                NettoyerProcessusTermines(listeProcessus);

                // Vérifie si la limite de 5 processus est atteinte
                if (listeProcessus.Count >= MAX_PROCESSUS_PAR_TYPE)
                {
                    string message = $"Limite atteinte : impossible de créer plus de {MAX_PROCESSUS_PAR_TYPE} instances de {nomFichier}.\n" +
                                    $"Actuellement {listeProcessus.Count} processus actifs.";
                    MessageBox.Show(message, "Limite de processus atteinte", 
                                    MessageBoxButton.OK, MessageBoxImage.Warning);
                    return;
                }

                // Construit le chemin complet et vérifie l'existence du fichier
                string cheminComplet = System.IO.Path.Combine(Environment.CurrentDirectory, nomFichier);
                if (!System.IO.File.Exists(cheminComplet))
                {
                    MessageBox.Show($"Le fichier {nomFichier} est introuvable dans le répertoire courant.", 
                                    "Erreur", MessageBoxButton.OK, MessageBoxImage.Error);
                    return;
                }

                // Configure et lance le processus
                Process nouveauProcessus = new Process();
                nouveauProcessus.StartInfo.FileName = cheminComplet;
                nouveauProcessus.StartInfo.UseShellExecute = true;
                nouveauProcessus.Start();

                // Ajoute le processus aux listes de suivi
                listeProcessus.Add(nouveauProcessus);
                tousLesProcessus.Add(new ProcessInfo(nouveauProcessus, typeProcessus));

                // Met à jour l'interface
                MettreAJourCompteurs();
                MettreAJourAffichageProcessus();
            }
            catch (Exception ex)
            {
                MessageBox.Show($"Erreur lors du lancement de {nomFichier}:\n{ex.Message}", 
                                "Erreur", MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }

        /// Supprime un processus spécifique et met à jour les listes
        private void SupprimerProcessus(Process processus, string type, string description)
        {
            try
            {
                // Arrête le processus s'il est encore actif
                if (!processus.HasExited)
                {
                    processus.Kill();
                    processus.WaitForExit();
                }

                // Supprime le processus de la liste appropriée selon son type
                if (type == "Ballon")
                {
                    processusBalloon.Remove(processus);
                }
                else if (type == "Premier")
                {
                    processusPremier.Remove(processus);
                }

                // Supprime également de la liste globale
                tousLesProcessus.RemoveAll(p => p.Processus == processus);

                // Met à jour l'interface
                MettreAJourCompteurs();
                MettreAJourAffichageProcessus();
            }
            catch (Exception ex)
            {
                MessageBox.Show($"Erreur lors de la suppression :\n{ex.Message}", 
                                "Erreur", MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }

        /// Arrête tous les processus d'une liste donnée
        private void ArreterTousLesProcessus(List<Process> listeProcessus, string nomFichier)
        {
            try
            {
                // Parcourt tous les processus de la liste
                foreach (Process processus in listeProcessus.ToList())
                {
                    try
                    {
                        // Arrête le processus s'il est encore actif
                        if (!processus.HasExited)
                        {
                            processus.Kill();
                            processus.WaitForExit();
                        }

                        // Supprime de la liste globale
                        tousLesProcessus.RemoveAll(p => p.Processus == processus);
                    }
                    catch (Exception ex)
                    {
                        // Continue même si un processus échoue
                        MessageBox.Show($"Erreur lors de l'arrêt d'un processus : {ex.Message}", 
                                        "Avertissement", MessageBoxButton.OK, MessageBoxImage.Warning);
                    }
                }

                // Vide complètement la liste
                listeProcessus.Clear();
            }
            catch (Exception ex)
            {
                MessageBox.Show($"Erreur lors de l'arrêt des processus : {ex.Message}", 
                                "Erreur", MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }

        /// Supprime les processus terminés des listes
        private void NettoyerProcessusTermines(List<Process> listeProcessus)
        {
            // Supprime les processus dont HasExited est true
            listeProcessus.RemoveAll(p => p.HasExited);
            tousLesProcessus.RemoveAll(p => p.Processus.HasExited);
        }


        /// Met à jour les compteurs affichés sur les boutons et leur état (activé/désactivé)
        private void MettreAJourCompteurs()
        {
            // Nettoie les processus terminés
            NettoyerProcessusTermines(processusBalloon);
            NettoyerProcessusTermines(processusPremier);

            // Met à jour le texte des boutons avec le nombre actuel/maximum
            btnLancerBallon.Content = $"Lancer Ballon/Appli_Ballon.exe ({processusBalloon.Count}/{MAX_PROCESSUS_PAR_TYPE})";
            btnLancerPremier.Content = $"Lancer Premier/Appli_Premier.exe ({processusPremier.Count}/{MAX_PROCESSUS_PAR_TYPE})";

            // Désactive les boutons si la limite est atteinte
            btnLancerBallon.IsEnabled = processusBalloon.Count < MAX_PROCESSUS_PAR_TYPE;
            btnLancerPremier.IsEnabled = processusPremier.Count < MAX_PROCESSUS_PAR_TYPE;
        }

        /// Met à jour l'affichage du nombre de processus et de leurs PIDs
        private void MettreAJourAffichageProcessus()
        {
            // === Mise à jour pour les processus Ballon ===
            txtNombreBallon.Text = $"Nombre: {processusBalloon.Count}";

            if (processusBalloon.Count > 0)
            {
                // Construit la liste des PIDs actifs
                StringBuilder pidListBallon = new StringBuilder();
                foreach (var proc in processusBalloon)
                {
                    if (!proc.HasExited)
                    {
                        pidListBallon.AppendLine($"PID: {proc.Id}");
                    }
                }
                txtPIDBallon.Text = pidListBallon.ToString().TrimEnd();
            }
            else
            {
                txtPIDBallon.Text = "Aucun processus";
            }

            // === Mise à jour pour les processus Premier ===
            txtNombrePremier.Text = $"Nombre: {processusPremier.Count}";

            if (processusPremier.Count > 0)
            {
                // Construit la liste des PIDs actifs
                StringBuilder pidListPremier = new StringBuilder();
                foreach (var proc in processusPremier)
                {
                    if (!proc.HasExited)
                    {
                        pidListPremier.AppendLine($"PID: {proc.Id}");
                    }
                }
                txtPIDPremier.Text = pidListPremier.ToString().TrimEnd();
            }
            else
            {
                txtPIDPremier.Text = "Aucun processus";
            }
        }


        /// Arrête tous les processus lors de la fermeture de l'application
        protected override void OnClosing(System.ComponentModel.CancelEventArgs e)
        {
            // Arrête proprement tous les processus avant de fermer
            ArreterTousLesProcessus(processusBalloon, "Ballon/Appli_Ballon.exe");
            ArreterTousLesProcessus(processusPremier, "Premier/Appli_Premier.exe");
            base.OnClosing(e);
        }
    }
}