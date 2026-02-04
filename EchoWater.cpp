#define BLYNK_PRINT Serial
#define BLYNK_TEMPLATE_ID "TMPL2XIv77sOz"
#define BLYNK_TEMPLATE_NAME "Automação Projeto"
#define BLYNK_AUTH_TOKEN "jFOmpUoHZvNCnJCexn02DSfGxEc7TqDp"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <Ultrasonic.h>
#include <LiquidCrystal_I2C.h>

 LiquidCrystal_I2C lcd(0x27,16,2); // Sda:21 Scl:22

char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = "Sandra";
char pass[] = "tx30rx80";

// Define os pinos para o trigger e echo dos sensores ultrassônicos
#define pino_triggerCisterna 25 //Cisterna
#define pino_echoCisterna 33

#define pino_triggerCaixaDaAgua 27 //Caixa da Agua
#define pino_echoCaixaDaAgua 26


#define BombaLigada 4

#define wifiLed    2   //D2

#define PinoDoReleBomba  13 //pino do rele 

#define  AguaDaRua 5 

#define BotaoManual 16
bool EstadoDaAutomacao = true;

#define BotaoTestaBomba 17

#define NecessitaCloro 18 
unsigned long int TempoDeStart =0;
unsigned long int TempoDesligado = 0;
bool EstadoLedCloro = false;

Ultrasonic ultrasonicCist(pino_triggerCisterna, pino_echoCisterna); //sensor ultrassonico da cisterna
Ultrasonic ultrasonicCaixa(pino_triggerCaixaDaAgua , pino_echoCaixaDaAgua);  //sensor ultrassonico da Caixa da agua

// Distâncias para calcular o nível de água nas cisternas
int DistanciaCisternaVazia = 32;  // Distância quando a cisterna está vazia
int DistanciaCisternaCheia = 5;    // Distância quando a cisterna está cheia
int NivelDaCisterna;

int DistanciaCaixaDaAguaVazia = 23;  // Distância quando a caixa d'água está vazia
int DistanciaCaixaDaAguaCheia = 5;    // Distância quando a caixa d'água está cheia
int NivelDaCaixaDaAgua;


// Inicialização do temporizador para tarefas assíncronas
BlynkTimer timer;


// Função para sincronizar widgets virtuais após a conexão com o servidor Blynk
BLYNK_CONNECTED() {                                     //Função Blynk
  Blynk.syncVirtual(V1);
  Blynk.syncVirtual(V2);
  Blynk.syncVirtual(V3);
  Blynk.syncVirtual(V4);
}

bool ledState = false;
BLYNK_WRITE(V5) {
  ledState = param.asInt();
  digitalWrite(BombaLigada , ledState);
}


BLYNK_WRITE(V6) {
  EstadoLedCloro = param.asInt();
  digitalWrite(NecessitaCloro , EstadoLedCloro);
}

bool estadoDaBomba = false;
BLYNK_WRITE(V8) {
    estadoDaBomba = param.asInt();
  }


BLYNK_WRITE(V0) {
  EstadoLedCloro = param.asInt();
  digitalWrite(NecessitaCloro , EstadoLedCloro);
  Blynk.virtualWrite(V6, LOW);
   EstadoLedCloro = false;
   TempoDesligado = millis();
}

void checkBlynkStatus() { // called every 3 seconds by SimpleTimer

  bool isconnected = Blynk.connected();
  if (isconnected == false) {
    //Serial.println("Blynk Not Connected");
    digitalWrite(wifiLed, LOW);
  }
  if (isconnected == true) {
    digitalWrite(wifiLed, HIGH);
    //Serial.println("Blynk Connected");
  }
}



// Função para configurar o ambiente
void setup() {
  lcd.init();
  lcd.backlight();
  
  lcd.setCursor(0, 0);
  lcd.print("Cist:");
  lcd.setCursor(0, 1);
  lcd.print("CaixaA:");
  lcd.setCursor(12, 0);
  lcd.print("bom:");

  
  Serial.begin(9600);

  WiFi.begin(ssid, pass);
  timer.setInterval(2000L, checkBlynkStatus); // check if Blynk server is connected every 2 seconds

  Blynk.config(auth);

  pinMode(pino_echoCisterna, INPUT);
  pinMode(pino_triggerCisterna, OUTPUT);

  pinMode(pino_echoCaixaDaAgua, INPUT);
  pinMode(pino_triggerCaixaDaAgua , OUTPUT);

  pinMode(PinoDoReleBomba , OUTPUT);

  pinMode(wifiLed,OUTPUT);

  pinMode(BombaLigada , OUTPUT);

  pinMode(AguaDaRua,OUTPUT);

  pinMode(NecessitaCloro, OUTPUT); 

  pinMode(BotaoManual,INPUT_PULLUP);

  pinMode(BotaoTestaBomba,INPUT_PULLUP);



}


// Função principal para executar as operações
void loop() {     //Função Loop

  // Lê as informações dos sensores ultrassônicos
  float cmCisterna;
  float cmCaixaDaAgua;
  cmCisterna = ultrasonicCist.read();
  cmCaixaDaAgua = ultrasonicCaixa.read();


 // Calcula o percentual de água nas cisternas
  NivelDaCisterna = map((int)cmCisterna, DistanciaCisternaVazia, DistanciaCisternaCheia , 0, 100); //nivel
  NivelDaCaixaDaAgua = map((int)cmCaixaDaAgua, DistanciaCaixaDaAguaVazia, DistanciaCaixaDaAguaCheia, 0, 100);

  // Exibe informações no monitor serial
  Serial.print("Cisterna cm: ");
  Serial.print(cmCisterna);
  Serial.print("/CaixaDaAgua em cm: ");
  Serial.print(cmCaixaDaAgua);
  Serial.print("\n");

   lcd.setCursor(5, 0); 
   if(NivelDaCisterna<0)NivelDaCisterna=0;
   lcd.print(NivelDaCisterna);
   lcd.print("%   ");

   lcd.setCursor(7, 1); 
   if(NivelDaCaixaDaAgua<0)NivelDaCaixaDaAgua=0;
   lcd.print(NivelDaCaixaDaAgua);
   lcd.print("%  ");




  // Atualiza os widgets virtuais no aplicativo Blynk
  Blynk.virtualWrite(V1, NivelDaCisterna);
  Blynk.virtualWrite(V2, (String(cmCisterna) + " cm"));
  
  Blynk.virtualWrite(V3, NivelDaCaixaDaAgua);
  Blynk.virtualWrite(V4, (String(cmCaixaDaAgua) + " cm"));



    // Verifica se o LED está desligado e se passaram 60 segundos desde que foi desligado
    if (EstadoLedCloro == false && millis() - TempoDesligado >= 60000) {
        digitalWrite(NecessitaCloro, HIGH); // Ligue o LED
        Blynk.virtualWrite(V6, HIGH);
        EstadoLedCloro = true;
        Blynk.logEvent("lembretecloro","ColoqueCloro");
    }



if( NivelDaCaixaDaAgua < 10){  //
    
    digitalWrite(AguaDaRua,HIGH);
  }
else{
    digitalWrite(AguaDaRua,LOW);
   }


EstadoDaAutomacao = digitalRead(BotaoManual) ? true : false;
Serial.print(EstadoDaAutomacao);

  if(EstadoDaAutomacao == true){ //logica automatica

  if ( NivelDaCisterna >= 50 && NivelDaCaixaDaAgua < 40 ) {
    digitalWrite(PinoDoReleBomba , HIGH);
    Blynk.logEvent("bld", "A bomba está ligada");
    digitalWrite(BombaLigada , HIGH);
    Blynk.virtualWrite(V5, HIGH);
  
   lcd.setCursor(13, 1); 
   lcd.print("Lig");
  } 
   else if (NivelDaCisterna <= 20 || NivelDaCaixaDaAgua >= 101) {
    digitalWrite(PinoDoReleBomba , LOW);
    digitalWrite(BombaLigada , LOW);
    Blynk.virtualWrite(V5, LOW);
  
   lcd.setCursor(13, 1); 
   lcd.print("des");
   }} // fim da logica automatica
    
    //logica manual
    else{
    if (digitalRead(BotaoTestaBomba) == LOW || estadoDaBomba == true) {
    digitalWrite(PinoDoReleBomba , HIGH);
    digitalWrite(BombaLigada , HIGH);
    Blynk.virtualWrite(V5, HIGH);
  
   lcd.setCursor(13, 1); 
   lcd.print("Lig");
  }
  else{
    digitalWrite(PinoDoReleBomba , LOW);
    digitalWrite(BombaLigada , LOW);
    Blynk.virtualWrite(V5, LOW);

   lcd.setCursor(13, 1); 
   lcd.print("des"); }} //fim da logica manual

  
  Blynk.run();
  timer.run();

}
