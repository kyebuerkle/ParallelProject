/*  Kye Buerkle, 10/10/2025
    logger.h

    Header file for the Logger class.
    Basic logger module for the Parallel Processing project.

    Implementation:
    LogFileHandler and Logger
    Handler will be the overarching File, it will handle all the Loggers beneath it
    Logger will be where the logs are outputted 

    LogFileHandler:
    - Main file, that holds all the Loggers' outputs
    - Overarching min and max LogLevel
    - (optional) Max lines (in case large stack trace)
    - (optional) default format

    Logger:
    - formats the message
        - Timestamp
        - File name
        - Log Level
        - line number
        - (optional) stack trace
        - (optional) max lines
    - filters log level
    
    to use, make the Loggers, then attach them to the LogFileHandler, then call fucntions
    Logger normal_logger(format, filter);
    Logger error_logger(format, filter);
    LogFileHandler log_fh([normal_logger, error_logger]);

    log_fh:log(LogLevel, message);

    (Loggers can be in more than one Handler, and Handlers can have more than one logger)
*/

#ifndef LOGGER_H
#define LOGGER_H

#include <fstream>
#include <string>
#include <source_location>

using namespace std;

enum LogLevel { DEBUG, INFO, WARNING, ERROR, CRITICAL };

class Logger {
public:
    explicit Logger(const string& filename);
    ~Logger();
    void log(LogLevel level, const string& message, const source_location& source = source_location::current());

private:
    ofstream logFile;

    // Converts log level to a string for output
    string levelToString(LogLevel level);
};

#endif // LOGGER_H