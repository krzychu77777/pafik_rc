#ifndef PAFIK_GROUND_ST_IO
#define PAFIK_GROUND_ST_IO

#ifdef ARDUINO

    #include <Arduino.h>
    #include <nRF24L01.h> 
    #include <RF24.h>  
    #include <stdint.h>
    
    #include "Structs.h" 
    #include "../../../../shared/CommProtocol.h"
    #define BUTTON_1 9
    #define BUTTON_2 10

    // piny na Arduino
    const uint8_t DATA_PIN = 2;   // D2 -> SER rejestru: przesylamy bity
    const uint8_t CLOCK_PIN = 3;  // D3 -> SRCLK: zegar przesuwajacy bity
    const uint8_t LATCH_PIN = 4;  // D4 -> RCLK: zatwierdzanie wyjsc rejestru
    const uint8_t LCD_E = 5;      // D5 -> E wyswietlacza LCD

    // piny dla rejestru przesuwnego
    const uint8_t LCD_RS_BIT = 4;

    class ShiftRegister
    {
    private:
        uint8_t registerState = 0;
        uint8_t cursorRow = 0;
        uint8_t cursorCol = 0;

        void updateRegister() {
            digitalWrite(LATCH_PIN, LOW);  // Przygotuj rejestr do aktualizacji wyjsc

            shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, registerState);
            // Wyslij 8 bitow: od bitu 7 do bitu 0

            digitalWrite(LATCH_PIN, HIGH); // Przepisz przeslane bity na wyjscia Q0-Q7
        }

        void sendNibble(uint8_t nibble, bool isData) {
            registerState &= 0xE0;
            // Wyzeruj bity Q0-Q4.
            // Zachowaj bity Q5-Q7 przeznaczone w przyszlosci dla LED.

            registerState |= (nibble & 0x0F);
            // Umiesc 4 najmlodsze bity w Q0-Q3 rejestru.

            if (isData) {
                registerState |= (1 << LCD_RS_BIT);
                // Ustaw RS=1, jezeli wysylamy znak.
            }

            digitalWrite(LCD_E, LOW); // E musi byc LOW przed ustawieniem danych
            updateRegister();        // Ustaw dane i RS na wyjsciach rejestru

            delayMicroseconds(1);     // Daj sygnalom czas na ustabilizowanie

            digitalWrite(LCD_E, HIGH); // Rozpocznij impuls zatwierdzajacy
            delayMicroseconds(1);      // Utrzymaj impuls przez 1 mikrosekunde
            digitalWrite(LCD_E, LOW);  // LCD odczytuje dane przy opadajacym zboczu E

            delayMicroseconds(100);    // Poczekaj na wykonanie zwyklej operacji LCD
        }

        void sendByte(uint8_t value, bool isData) {
            sendNibble(value >> 4, isData);
            // Najpierw wyslij starsze 4 bity bajtu

            sendNibble(value & 0x0F, isData);
            // Potem wyslij mlodsze 4 bity bajtu
        }


        void lcdCommand(uint8_t command) {
            sendByte(command, false); // RS=0: wysylamy instrukcje LCD

            if (command == 0x01 || command == 0x02) {
                delay(2); // Czyszczenie i powrot kursora trwaja dluzej
            }
        }

        void lcdInit() {
            delay(50); // Poczekaj na uruchomienie sterownika LCD

            sendNibble(0x03, false); // Pierwszy sygnal inicjalizacyjny
            delay(5);                // Wymagane dluzsze oczekiwanie

            sendNibble(0x03, false); // Powtorz inicjalizacje
            delayMicroseconds(200);  // Krotkie oczekiwanie

            sendNibble(0x03, false); // Trzecie powtorzenie
            delayMicroseconds(200);  // Krotkie oczekiwanie

            sendNibble(0x02, false); // Przelacz LCD na tryb 4-bitowy

            lcdCommand(0x28); // Interfejs 4-bitowy, 2 linie, znaki 5x8
            lcdCommand(0x08); // Tymczasowo wylacz wyswietlanie
            lcdCommand(0x01); // Wyczysc ekran
            lcdCommand(0x06); // Po kazdym znaku przesuwaj kursor w prawo
            lcdCommand(0x0C); // Wlacz wyswietlanie, ukryj kursor
        }

    public:
        ShiftRegister() {
            lcdInit();
        }
        void lcdWrite(char character) {
            sendByte((uint8_t)character, true);
            // RS=1: wysylamy kod znaku
            cursorRow++;
            cursorCol++;
        }

        void lcdPrint(const char* text) {
            while (*text != '\0') {
                // Dopoki nie napotkamy konca lancucha tekstowego...
                if(cursorCol<16) {
                    lcdWrite(*text); 
                    text++;  
                }
                else break;      
            }
        }

        void lcdSetCursor(uint8_t column, uint8_t row) {
            uint8_t address = (row == 0 ? 0x00 : 0x40) + column;
            // Wylicz adres pamieci LCD dla wybranej pozycji

            lcdCommand(0x80 | address);
            cursorRow = row;
            cursorCol = column;
        }

        void lcdClear() {
            lcdCommand(0x01);
        }

    };


    class Input {
        public:
            Input(Buffer& empty_buffer) : buffer(empty_buffer) {}
            Buffer& buffer;

            void scan_inputs() {
                if (digitalRead(BUTTON_1)==HIGH) {
                    Command cmd1 {Controller,Throttle,100};
                    Command cmd2 {Controller,Steering,0};
                    buffer.push(cmd1);
                    buffer.push(cmd2);
                }
                else if (digitalRead(BUTTON_2)==HIGH) {
                    Command cmd1 {Controller,Throttle,-100};
                    Command cmd2 {Controller,Steering,0};
                    buffer.push(cmd1);
                    buffer.push(cmd2);
                }
                
                // taką serię if-ów dodawać dla każdego osobnego źródła
            }   
    };

    class RadioSession {
        private:
        CurrentState& state;
        RF24& radio;
        Logger& logger;
        uint16_t id = 0;

        public:
        RadioSession (CurrentState& state, RF24& radio, Logger& logger): 
            state(state), radio(radio), logger(logger) {}

        void update() {
            if (id<UINT16_MAX) {id++;}
            else {id = 0;}

            uint8_t flags = 0;
            flags |= state.override << 0;   // pierwszy bit
            flags |= state.lights << 1;     // drugi z 8 bitów bajtu

            Packet packet {
                id,
                state.throttle, 
                state.steering,
                flags
            };

            // wysłanie pakietu i opcjonalny odbiór ack
            if (radio.write(&packet, sizeof(packet)) && radio.isAckPayloadAvailable()) {
                BackLog incoming;
                radio.read(&incoming, sizeof(incoming));
                logger.car_response(incoming);
            }
        }

        bool ping() {
            BackLog check {SETUP, pinging};
            bool success = radio.write(&check, sizeof(check));
            return success;
        }
    };

#endif
#endif