#include "mega32u4.h"
#include "atmega32u4_usb.h"

int main(void)
{
    usb()->enable();

    while (1)
    {
        if (usb()->connected() && usb()->available())
        {
            char* msg = usb()->gets();
            usb()->puts("Echo: ");
            usb()->puts(msg);
        }
    }
}

