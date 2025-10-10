/* Kye Buerkle, 10/08/2025
    main.cpp

    Main program
*/

#include <cstdlib>
#include "logger.h"

int main() {
    Logger logger("app.log");
    logger.log(INFO, "Application started.");
    logger.log(WARNING, "Low memory warning.");
    logger.log(ERROR, "Failed to load configuration.");
    return 0;
}