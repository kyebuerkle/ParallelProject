/*  Kye Buerkle, 10/10/2025
    logger.cpp

    Implementation of the Logger class.
*/

#include "logger.h"
#include <string>
#include <sstream>
#include <ctime>
#include <iostream>
#include <fstream>
#include <source_location>  // this is how I get the name and line from the file

using namespace std;

/** @brief Constructor for Logger
 * 
 * Opens file
 * 
 * @param[string] filename is the name and dir of the file
 */
Logger::Logger(const string& filename)
    : logFile(filename)
{
    if (!logFile.is_open()) {
        cerr << "Error opening log file." << endl;
    }
}

/** @brief Destructor for Logger
 * 
 * Closes file
 */
Logger::~Logger()
{
    logFile.close();
}

/** @brief function to log to Logger
 * 
 */
void Logger::log(LogLevel level, const string& message, const source_location& source)
{
    // Get current timestamp
    time_t now = time(0);
    tm* timeinfo = localtime(&now);
    char timestamp[20];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", timeinfo);

    stringstream logEntry;
    logEntry << "[" << timestamp << "], " << source.file_name() << ", line: " << source.line() << ": "
             << levelToString(level) << ": " << message << endl;

    // Output to console
    // cout << logEntry.str();

    // Output to log file
    if (logFile.is_open()) {
        logFile << logEntry.str();
        logFile.flush();
    }
}

// Converts log level to a string for output
string Logger::levelToString(LogLevel level)
{
    switch (level) {
        case DEBUG: return "DEBUG";
        case INFO: return "INFO";
        case WARNING: return "WARNING";
        case ERROR: return "ERROR";
        case CRITICAL: return "CRITICAL";
        default: return "UNKNOWN";
    }
}