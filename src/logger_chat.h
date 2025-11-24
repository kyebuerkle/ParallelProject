/*  Kye Buerkle, 10/08/2025
    logger.h

    Header file for the Logger class.
    Basic logger module for the Parallel Processing project.
        used ChatGPT for first version
*/

#ifndef LOGGER_H
#define LOGGER_H

#include <fstream>
#include <string>
#include <format>
#include <sstream>
#include <ctime>
#include <iostream>

using namespace std;

// Enum to represent log levels
enum LogLevel { DEBUG, INFO, WARNING, ERROR, CRITICAL };

class Logger 
{
public:
	// Constructor: Opens the log file in append mode
	explicit Logger(const string& filename);

	// Destructor: Closes the log file
	~Logger();

	// Logs a message with a given log level
	// in message us {} for args
	// Ex. (INFO, "show var: {}", var)
	template <typename... Args>
	void log(LogLevel level, const std::string& message, Args&&... args)
	{
		// Timestamp
		time_t now = time(0);
		tm* timeinfo = localtime(&now);
		char timestamp[20];
		strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", timeinfo);

		// Formatting
		std::string formatted;
		if constexpr (sizeof...(args) > 0) {
			formatted = std::vformat(message, std::make_format_args(args...));
		} else {
			formatted = message;
		}

		// Log entry
		std::stringstream entry;
		entry << "[" << timestamp << "] "
			<< levelToString(level) << ": "
			<< formatted << "\n";

		if (logFile.is_open()) {
			logFile << entry.str();
			logFile.flush();
		}
	}

	std::string clk_start_show()
	{ 
		clk_start = std::clock();
		clk_start_str = to_string(1000.0 * clk_start / CLOCKS_PER_SEC) + " ms";
		return clk_start_str; 
	}
	std::string clk_end_show()
	{ 
		clk_end = std::clock();
    	clk_total_str = to_string(1000.0 * (clk_end - clk_start) / CLOCKS_PER_SEC) + " ms";
		return clk_total_str;
	}
	std::string clk_now_show()
	{
		std::string ret = to_string(1000.0 * std::clock() / CLOCKS_PER_SEC) + " ms";
		return ret;
	}

	std::clock_t clk_start;
	std::clock_t clk_end;
private:
	ofstream logFile; // File stream for the log file

	// Converts log level to a string for output
	string levelToString(LogLevel level)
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

	std::string clk_start_str;
	std::string clk_total_str;
};

/*
// class used to start and end clock
class KoolKlock
{
public: 
	explicit KoolKlock()
	{
		clk_start = std::clock();
    	clk_start_str = to_string(1000.0 * clk_start / CLOCKS_PER_SEC) + " ms";
	}
	~KoolKlock(){}

	std::string clk_start_show(){ return clk_start_str; }
	std::string clk_end_show()
	{ 
		clk_end = std::clock();
    	clk_total_str = to_string(1000.0 * (clk_end - clk_start) / CLOCKS_PER_SEC) + " ms";
		return clk_total_str;
	}

private:
	std::clock_t clk_start;
	std::clock_t clk_end;
	std::string clk_start_str;
	std::string clk_total_str;
};
*/
#endif // LOGGER_H