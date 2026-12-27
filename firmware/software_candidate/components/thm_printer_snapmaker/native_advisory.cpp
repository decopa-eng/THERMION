#include "thm/native_printer_advisory.hpp"
namespace thm::candidate {
template class NativePrinterAdvisory<pa::PrinterProvider::snapmaker,TransportLane::http>;
template class NativePrinterAdvisory<pa::PrinterProvider::snapmaker,TransportLane::websocket>;
}
