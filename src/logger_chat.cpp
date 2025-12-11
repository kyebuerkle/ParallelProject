/* Kye Buerkle, 10/08/2025
   logger.cpp

   Implementation of the Logger class.
    ChatGPT
*/

#include "logger_chat.h"
#include <string>
#include <sstream>
#include <ctime>
#include <iostream>
#include <fstream>
#include <format>

using namespace std;

// Constructor
Logger::Logger(const string& filename)
    : logFile(filename)
{
	if (!logFile.is_open()) {
		cerr << "Error opening log file." << endl;
	}

	clk_start = std::clock();
	clk_start_str = to_string(1000.0 * clk_start / CLOCKS_PER_SEC) + " ms";
}

// Destructor
Logger::~Logger()
{
	logFile.close();
}

// Logs a message with a given log level
// template <typename... Args>
/*
void Logger::log(LogLevel level, const string& message, Args&&... args)
{
	// Get current timestamp
	time_t now = time(0);
	tm* timeinfo = localtime(&now);
	char timestamp[20];
	strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", timeinfo);

	// format message
	string new_message = format(message, forward<Args>(args)...);

	// Create log entry
	stringstream logEntry;
	logEntry << "[" << timestamp << "] "
				<< levelToString(level) << ": " << new_message << endl;

	// Output to console
	// cout << logEntry.str();

	// Output to log file
	if (logFile.is_open()) {
		logFile << logEntry.str();
		logFile.flush();
	}
}*/

// Converts log level to a string for output
/*string Logger::levelToString(LogLevel level)
{
    switch (level) {
        case DEBUG: return "DEBUG";
        case INFO: return "INFO";
        case WARNING: return "WARNING";
        case ERROR: return "ERROR";
        case CRITICAL: return "CRITICAL";
        default: return "UNKNOWN";
    }
}*/