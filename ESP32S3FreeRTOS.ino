#include <Arduino.h>

// Task handles to keep track of our FreeRTOS tasks
TaskHandle_t HeavyMathTask;
TaskHandle_t SerialInputTask;

// --- CORE 0 TASK: Heavy Number Crunching ---
#include <cmath>

// --- CORE 0 TASK: Heavy Number Crunching (Fixed) ---
void calculatePrimes(void* pvParameters)
{
    int currentNumber = 2;
    int primesFound = 0; 
    
    for(;;) 
    {
        bool isPrime = true;
        int limit = std::sqrt(currentNumber);
        
        for (int i = 2; i <= limit; ++i) 
        {
            if (currentNumber % i == 0) 
            {
                isPrime = false;
                break;
            }
        }
        
        // We actually use the boolean here to keep a running total!
        if (isPrime)
        {
            primesFound++;
        }
        
        // Print our statistics every 50,000 numbers
        if (currentNumber % 50000 == 0)
        {
            Serial.print("[Core 0] Checked up to: ");
            Serial.print(currentNumber);
            Serial.print(" | Total Primes found: ");
            Serial.println(primesFound);
            
            // Yield time just enough to prevent a crash
            vTaskDelay(1 / portTICK_PERIOD_MS); 
        }
        
        currentNumber++;
    }
}

// --- CORE 1 TASK: Responsive UI / Serial Monitor ---
void handleSerialInput(void* pvParameters)
{
    for(;;) 
    {
        if (Serial.available() > 0) 
        {
            String input = Serial.readStringUntil('\n');
            input.trim();
            
            if (input.length() > 0)
            {
                Serial.print("[Core 1] Received your command instantly: ");
                Serial.println(input);
            }
        }
        
        // Small delay to yield time to other underlying Core 1 tasks (like WiFi)
        vTaskDelay(10 / portTICK_PERIOD_MS);
    }
}

void setup()
{
    Serial.begin(115200);
    
    // Wait for Serial to initialize
    vTaskDelay(2000 / portTICK_PERIOD_MS); 
    Serial.println("Starting Dual-Core FreeRTOS Demonstration...");
    Serial.println("Type anything in the Serial Monitor and press Enter!");

    // Pin the heavy math task to Core 0 (PRO_CPU)
    xTaskCreatePinnedToCore(
        calculatePrimes,   // Function to implement the task
        "HeavyMath",       // Name of the task
        10000,             // Stack size in words
        NULL,              // Task input parameter
        1,                 // Priority of the task
        &HeavyMathTask,    // Task handle
        0);                // Core where the task should run

    // Pin the responsive input task to Core 1 (APP_CPU)
    xTaskCreatePinnedToCore(
        handleSerialInput, 
        "SerialInput",     
        10000,             
        NULL,              
        1,                 
        &SerialInputTask,  
        1);                
}

void loop()
{
    // The default loop() runs on Core 1, but we can delete it 
    // to reclaim memory since FreeRTOS is handling everything!
    vTaskDelete(NULL);
}
