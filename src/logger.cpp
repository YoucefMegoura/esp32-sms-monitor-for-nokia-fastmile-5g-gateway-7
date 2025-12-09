#include "logger.h"
#include "config.h"
#include "telnetDebug.h"

Logger logger(static_cast<LogLevel>(LOG_LEVEL));

void Logger::sendToTelnet(const String& message) {
  if (telnetDebug.hasClient()) {
    telnetDebug.print(message);
  }
}
