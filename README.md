# Lesset

Calculator with...

Order of operations! Constants! Variables! Sliders! Lists! >110 predefined Functions! Custom Functions! Custom Operators! Table calculations! Graphing! Far too many decimal places of precision! Enough operators to make your head spin! Styling! Military grade scripting! Jank!

<img src="/Assets/graphNew.png" height="75%" width="75%">

To compile:

- Install Vulkan, nativefiledialog-extended

- Install the Boost C++ library https://www.boost.org/

- Get a copy of NotoSansMathRegular

- Check https://github.com/ocornut/imgui/blob/master/docs/FONTS.md#loading-font-data-embedded-in-source-code 

- Use https://github.com/ocornut/imgui/blob/master/misc/fonts/binary_to_compressed_c.cpp to turn the font into a C file.

- Rename that file to NotoSansMathRegular.hpp and make sure the names of the variables therein are "NotoSansMathRegular_compressed_size" and "NotoSansMathRegular_compressed_data"

- Copy implot.cpp, implot_demo.cpp, implot_items.cpp and imgui_stdlib.cpp into the folder with main.cpp

- Build using cmake

- Pray it works lol

The files imgui_styles.cpp and imgui_styles.h are vendored and slightly changed. [Repo](https://github.com/csprite/ImStyle)

This readme probably still sucks.

No coding agents or LLMs or similar were used for this. In case this line disappears, I have succumbed to the dark side.
