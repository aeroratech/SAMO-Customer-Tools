# Application Icon

samo-customer-tools.png is the unchanged user-supplied samo_customer_tools.png.
Its original transparent RGBA canvas is 1254 by 1254 pixels.

samo-customer-tools.ico contains 16, 20, 24, 32, 40, 48, 64, 96, 128, 192 and
256-pixel representations. It is a format conversion of the supplied artwork,
with no generated or redrawn elements. Regenerate it using Pillow:

```python
from PIL import Image

with Image.open("resources/icons/samo-customer-tools.png") as source:
    source.save("resources/icons/samo-customer-tools.ico", format="ICO",
                sizes=[(n, n) for n in (16, 20, 24, 32, 40, 48, 64, 96, 128, 192, 256)])
```

CMake embeds the PNG as a Qt resource. QApplication sets the default window icon
from that resource. The Windows RC embeds the ICO in SAMOCustomerTools.exe, and
Inno Setup uses the same ICO for the installer. Start menu and desktop shortcuts
use the installed executable's embedded icon.
