// ACS310-03E-02A1-4.h
// Address definitions for ABB ACS310-03E-02A1-4 Inverter

// https://search.abb.com/library/Download.aspx?DocumentID=3AUA0000048398&LanguageCode=it&DocumentPartId=1&Action=Launch

// Pagina 104 manuale
// accensione e spegnimento dell'uscita inverter  ->  12   DI1
// gestione della direzione di rotazione          ->  13   DI2
// regolazione della velocità,                    ->   2   AI1
// che nel nostro caso significa variazione della frequenza e della tensione seguendo una curva V/f.


static const int powerAddress = 0x4444;
static const int directionAddress = 0x4444;
static const int frequencyAddress = 0x4444;
