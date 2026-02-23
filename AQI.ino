/*******************************************************
Complete Weather Station with AQI
Board: Arduino Nano
*******************************************************/

#include <Wire.h>
#include <BH1750.h>
#include <DHT.h>
#include <Adafruit_BMP280.h>
#include <MQUnifiedsensor.h>
#include <SoftwareSerial.h>

/*******************************************************
GENERAL SETTINGS
*******************************************************/
#define Board "Arduino NANO"
#define Voltage_Resolution 5
#define ADC_Bit_Resolution 10

/*******************************************************
DHT SENSOR
*******************************************************/
#define DHTPIN 9
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

float humidity = 0;
float temperature = 0;

void read_dht()
{
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (!isnan(h)) humidity = h;
  if (!isnan(t)) temperature = t;
}

/*******************************************************
RAIN SENSOR
*******************************************************/
#define rain_pin A0
int rain = 0;

void read_rain()
{
  rain = map(analogRead(rain_pin), 0, 1023, 100, 0);
}

/*******************************************************
UV SENSOR
*******************************************************/
#define uv_pin A1
float uv_level = 0;

float mapfloat(float x,float in_min,float in_max,float out_min,float out_max)
{
  return (x-in_min)*(out_max-out_min)/(in_max-in_min)+out_min;
}

void read_uv()
{
  float uv_value = 0;

  for(int i=0;i<30;i++)
  {
    uv_value += mapfloat(3.3/675.0*analogRead(uv_pin),0.99,2.8,0.0,15.0);
    delay(1);
  }

  uv_level = uv_value/30.0;
}

/*******************************************************
LIGHT SENSOR BH1750
*******************************************************/
BH1750 lightMeter;
float lux=0;

void lux_begin()
{
  Wire.begin();
  lightMeter.begin();
}

void read_lux()
{
  lux = lightMeter.readLightLevel();
}

/*******************************************************
BMP280 PRESSURE SENSOR
*******************************************************/
Adafruit_BMP280 bmp;

float pressure=0;
float altitude=0;

void bmp_begin()
{
  if(!bmp.begin())
  {
    Serial.println("BMP280 ERROR");
  }
}

void read_bmp()
{
  pressure=bmp.readPressure();
  altitude=bmp.readAltitude(1013.25);
}

/*******************************************************
MQ135 AIR QUALITY SENSOR
*******************************************************/
#define MQ135_PIN A2
MQUnifiedsensor MQ135(Board,Voltage_Resolution,ADC_Bit_Resolution,MQ135_PIN,"MQ-135");

float ppmCO2=0;

void mq135_begin()
{
  MQ135.init();
  MQ135.setRegressionMethod(1);

  float R0=0;

  for(int i=0;i<10;i++)
  {
    MQ135.update();
    R0+=MQ135.calibrate(3.6);
  }

  MQ135.setR0(R0/10);
}

void read_mq135()
{
  MQ135.update();

  MQ135.setA(110.47);
  MQ135.setB(-2.862);

  ppmCO2=MQ135.readSensor();
}

/*******************************************************
DSM501 AQI SENSOR
*******************************************************/
#define pm10 6
#define pm25 5

unsigned long sampletime_ms=30000;
unsigned long starttime;

unsigned long lowpulsePM10=0;
unsigned long lowpulsePM25=0;

float concentrationPM10=0;
float concentrationPM25=0;

int AQI_value=0;
String AQI_status="";

void dsm_begin()
{
  pinMode(pm10,INPUT);
  pinMode(pm25,INPUT);

  starttime=millis();
}

int calculateAQI(float pm)
{
  if(pm<=12) return map(pm*10,0,120,0,50);
  else if(pm<=35.4) return map(pm*10,121,354,51,100);
  else if(pm<=55.4) return map(pm*10,355,554,101,150);
  else if(pm<=150.4) return map(pm*10,555,1504,151,200);
  else if(pm<=250.4) return map(pm*10,1505,2504,201,300);
  else if(pm<=350.4) return map(pm*10,2505,3504,301,400);
  else return map(pm*10,3505,5004,401,500);
}

void updateAQIStatus(int aqi)
{
  if(aqi<=50) AQI_status="GOOD";
  else if(aqi<=100) AQI_status="SATISFACTORY";
  else if(aqi<=150) AQI_status="MODERATE";
  else if(aqi<=200) AQI_status="POOR";
  else if(aqi<=300) AQI_status="VERY POOR";
  else AQI_status="SEVERE";
}

void read_dsm()
{
  lowpulsePM10+=pulseIn(pm10,LOW);
  lowpulsePM25+=pulseIn(pm25,LOW);

  if((millis()-starttime)>=sampletime_ms)
  {
    float ratioPM25=lowpulsePM25/(sampletime_ms*10.0);

    concentrationPM25=
    1.1*pow(ratioPM25,3)
    -3.8*pow(ratioPM25,2)
    +520*ratioPM25+0.62;

    AQI_value=calculateAQI(concentrationPM25);

    updateAQIStatus(AQI_value);

    lowpulsePM10=0;
    lowpulsePM25=0;

    starttime=millis();
  }
}

/*******************************************************
SETUP
*******************************************************/
void setup()
{
  Serial.begin(9600);

  dht.begin();
  lux_begin();
  bmp_begin();
  mq135_begin();
  dsm_begin();

  Serial.println("System Ready");
}

/*******************************************************
LOOP
*******************************************************/
void loop()
{
  read_dht();
  read_rain();
  read_uv();
  read_lux();
  read_bmp();
  read_mq135();
  read_dsm();

  Serial.print("Temp:");
  Serial.println(temperature);

  Serial.print("Humidity:");
  Serial.println(humidity);

  Serial.print("Rain:");
  Serial.println(rain);

  Serial.print("UV:");
  Serial.println(uv_level);

  Serial.print("Lux:");
  Serial.println(lux);

  Serial.print("CO2:");
  Serial.println(ppmCO2);

  Serial.print("AQI:");
  Serial.print(AQI_value);
  Serial.print(" Status:");
  Serial.println(AQI_status);

  Serial.println("------------------");

  delay(2000);
}
