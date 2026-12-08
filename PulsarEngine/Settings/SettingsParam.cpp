#include <kamek.hpp>
#include <PulsarSystem.hpp>
#include <Config.hpp>
#include <Settings/SettingsParam.hpp>

namespace Pulsar {

namespace Settings {

u8 Params::radioCount[Params::pageCount] ={
    5, 5, 2, 4, 4, 2, 4 //menu, race, race2, host, OTT, KO, theme
};

u8 Params::scrollerCount[Params::pageCount] ={ 1, 1, 0, 1, 0, 2, 2 }; //menu, race, race2, host, OTT, KO, theme

u8 Params::buttonsPerPagePerRow[Params::pageCount][Params::maxRadioCount] = //first row is PulsarSettingsType, 2nd is rowIdx of radio
{
    { 2, 2, 3, 2, 4, 0 }, //Menu
    { 2, 3, 2, 2, 3, 0 }, //Race
    { 3, 3, 0, 0, 0, 0 }, //Race 2
    { 2, 4, 2, 3, 0, 0 }, //Host
    { 3, 3, 2, 2, 0, 0 }, //OTT
    { 2, 2, 0, 0, 0, 0 }, //KO
    { 3, 4, 3, 2, 0, 0 }, //Theme
};

u8 Params::optionsPerPagePerScroller[Params::pageCount][Params::maxScrollerCount] =
{
    { 5, 0, 0, 0, 0}, //Menu
    { 4, 0, 0, 0, 0}, //Race
    { 0, 0, 0, 0, 0}, //Race 2
    { 7, 0, 0, 0, 0}, //Host
    { 0, 0, 0, 0, 0}, //OTT
    { 4, 4, 0, 0, 0}, //KO
    { 16, 16, 0, 0, 0}, //Theme
};

}//namespace Settings
}//namespace Pulsar
