#include "Keypad.h"              // Bibliothèque pour le clavier matriciel
#include "LiquidCrystal.h"       // Bibliothèque pour l'écran LCD
#include "string.h"              // Pour manipuler les chaînes de caractères

// Définition du clavier 4x3
const byte rows = 4;
const byte cols = 3;
char keys[rows][cols] = {{'1','2','3'},{'4','5','6'},{'7','8','9'},{'*','0','#'}};
byte rowPins[rows] = {25,26,27,28};
byte colPins[cols] = {22,23,24};

// Création des objets clavier et LCD
Keypad Clavier = Keypad(makeKeymap(keys),rowPins,colPins,rows,cols);
LiquidCrystal lcd(8,9,2,3,5,6); // Pins de l'écran LCD

char pin[5] = "";         // Stocke le code PIN entré
char pin_print[5] = "";   // Stocke le code affiché à l'écran avec des *
int compteur = 0;         // Compte le nombre de touches appuyées
int stop = 0;             // Indique si le remplissage a été fait

float P_SP22 = 4.30;      // Prix du carburant

void setup() {
  pinMode(A1, INPUT);     // Capteur de lumière
  pinMode(12, INPUT);     // Détection de carte
  pinMode(4, INPUT);      // Bouton de pompe (BP_SP22)
  pinMode(10, INPUT);     // Détection du pistolet (RD_GUN)
  randomSeed(analogRead(A0)); // Initialisation du générateur aléatoire
  lcd.begin(16,2);        // Initialisation de l'écran LCD
  lcd.setCursor(0,0);     // Position du curseur
}

void loop() {
  bool RD_GUN = digitalRead(10);  // Lecture du pistolet
  int kill = 0;                   // Indique si la transaction a échoué
  int NIGHT_SENSOR = analogRead(A1); // Lecture du capteur de lumière

  // Si station fermée (nuit)
  if (NIGHT_SENSOR < 2.35){
    lcd.print("Closed Station");
    while(NIGHT_SENSOR < 2.35){
      NIGHT_SENSOR = analogRead(A1); // Attente jusqu'à ce que la lumière soit suffisante
    }
    lcd.clear(); // Efface l'écran
  }

  int LPT = random(61); // Quantité de carburant initiale aléatoire (0-60)
  lcd.print("Insert your card");
  bool I_CARD = digitalRead(12); // Détection de la carte
  while (I_CARD == 0){
    I_CARD = digitalRead(12); // Attente d'insertion
  }
  lcd.clear();

  int rates = 0;      // Nombre d'essais incorrects
  int reussite = 0;   // Si le code est correct
  int compteur = 0;   // Réinitialisation du compteur de touches

  // Boucle de tentative de code PIN
  while (rates != 3 && reussite == 0){
    char touche = Clavier.getKey(); // Lecture d'une touche

    lcd.setCursor(3,0);
    lcd.print("Saisir code");

    if (touche != NO_KEY){
      if (compteur < 4){
        pin[compteur] = touche;           // Stocke la touche dans le code
        if (compteur != 0){
          pin_print[compteur-1] = '*';    // Remplace l'affichage par une *
        }
        pin_print[compteur] = touche;     // Affiche la dernière touche
        compteur += 1;
        lcd.setCursor(7,1);
        lcd.print(pin_print);            // Affiche le code partiellement masqué
      }
    }

    // Si le code est correct
    if (strcmp(pin, "7358") == 0){
      reussite = 1;
      lcd.clear();
      lcd.print("Code Bon");
      delay(1000);
      lcd.clear();
    }
    // Si 4 chiffres saisis et code incorrect
    else if (compteur == 4 && (strcmp(pin, "7358") != 0)) {
      rates = rates + 1;
      strcpy(pin, "");                   // Réinitialisation du code
      strcpy(pin_print, "");             // Réinitialisation de l'affichage
      for (int i = 0; i < 5; i++) {
        pin[i] = '\0';                   // Nettoyage du tableau
        pin_print[i] = '\0';
      }
      compteur = 0;
      lcd.clear();
      lcd.print("Code Faux");
      delay(1000);
      lcd.clear();
    }
  }

  // Si le code est faux 3 fois
  if (reussite == 0){
    lcd.clear();
    lcd.print("Card declined & blocked... ");
    lcd.setCursor(0, 1);
    lcd.print("take your card");
    delay(3000);
    kill = 1;
  } else {
    // Si code correct, attendre que la carte soit retirée
    lcd.clear();
    lcd.print("Take your CARD");
    while(I_CARD == 1){
      I_CARD = digitalRead(12);
    }
  }

  int plein = LPT;   // Niveau de remplissage actuel
  float prix = 0;    // Prix à payer

  // Si la station est active et le client non bloqué
  if (LPT <= 40 && kill != 1){
    lcd.clear();
    lcd.print("Help yourself !");
    RD_GUN = digitalRead(10);

    // Attente de la prise du pistolet
    lcd.clear();
    lcd.print("Veuillez prendre");
    lcd.setCursor(0,1);
    lcd.print("le pistolet...");
    while (digitalRead(10) == 0); // attendre que le pistolet soit pris

    lcd.clear();
    lcd.print("Appuyez pour demarrer");

    while (digitalRead(10) == 1) { // Tant que le pistolet est en main
      if (digitalRead(4) == 1) { // Si bouton appuyé
        int debut_appui = millis();
        while (digitalRead(4) == 1 && plein < 45) {
          if (millis() - debut_appui >= 1000) {
            plein += 2;
            prix = (plein - LPT) * P_SP22;

            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print(plein);
            lcd.setCursor(10, 0);
            lcd.print(prix);
            lcd.print("€");

            debut_appui = millis();  // redémarre le compteur
          }
        }
        stop = 1;
      }
    }
  }

  // Fin du remplissage
  if (stop == 1 && kill != 1){
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Remplissage terminé.");
    lcd.setCursor(0,1);
    lcd.print("Merci de raccrocher le pistolet.");
    RD_GUN = digitalRead(11);

    // Attente de raccrochage du pistolet
    while(RD_GUN == 1){
      RD_GUN = digitalRead(11);
    }

    // Affichage du résumé
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print(plein);
    lcd.print("Litres");
    lcd.setCursor(0,1);
    lcd.print("pour");
    lcd.print(prix);
    lcd.print("€");
    delay(3000);

    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("A Bientot !");
    delay(5000);
  }
}