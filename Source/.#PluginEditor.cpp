
The default interactive shell is now zsh.
To update your account to use zsh, please run `chsh -s /bin/zsh`.
For more details, please visit https://support.apple.com/kb/HT208050.
bash-3.2$ make
make: *** No targets specified and no makefile found.  Stop.
bash-3.2$ ld
ld: no object files specified
bash-3.2$ ls
PluginEditor.cpp        PluginProcessor.cpp
PluginEditor.h          PluginProcessor.h
bash-3.2$ cd ./
bash-3.2$ ls
PluginEditor.cpp        PluginProcessor.cpp
PluginEditor.h          PluginProcessor.h
bash-3.2$ cd ..
bash-3.2$ ls
build                   compile_commands.json   Source
CMakeLists.txt          libs
bash-3.2$ make
make: *** No targets specified and no makefile found.  Stop.
bash-3.2$ cd build
bash-3.2$ make 
[  1%] Building CXX object CMakeFiles/SNEEZE.dir/Source/PluginProcessor.cpp.o
/Users/nathanbalducci/JUCE/SNEEZE/Source/PluginProcessor.cpp:16:78: error: invalid suffi
x 'ff' on floating constant
   16 |                                                                 "Volume", 0.0ff,
      |                                                                              ^
/Users/nathanbalducci/JUCE/SNEEZE/Source/PluginProcessor.cpp:17:77: error: expected '>'
   17 |                                                                 1.0f, 0.5f));
      |                                                                             ^
/Users/nathanbalducci/JUCE/SNEEZE/Source/PluginProcessor.cpp:15:37: note: to match this 
'<'
   15 |   params.push_back(std::make_unique < juce::AudioParameterFloat("volume",
      |                                     ^
/Users/nathanbalducci/JUCE/SNEEZE/Source/PluginProcessor.cpp:90:2: error: expected '}'
   90 | }
      |  ^
/Users/nathanbalducci/JUCE/SNEEZE/Source/PluginProcessor.cpp:10:68: note: to match this 
'{'
   10 |       apvts(*this, nullptr, "Parameters", createParameterLayout()) {
      |                                                                    ^
3 errors generated.
make[2]: *** [CMakeFiles/SNEEZE.dir/Source/PluginProcessor.cpp.o] Error 1
make[1]: *** [CMakeFiles/SNEEZE.dir/all] Error 2
make: *** [all] Error 2
bash-3.2$ make
[  1%] Building CXX object CMakeFiles/SNEEZE.dir/Source/PluginProcessor.cpp.o
[  3%] Building CXX object CMakeFiles/SNEEZE.dir/Source/PluginEditor.cpp.o
[  4%] Linking CXX static library SNEEZE_artefacts/libSNEEZE_SharedCode.a
[ 33%] Built target SNEEZE
[ 35%] Linking CXX executable SNEEZE_artefacts/Standalone/SNEEZE.app/Contents/MacOS/SNEE
ZE
[ 54%] Built target SNEEZE_Standalone
[ 56%] Generating SNEEZE_artefacts/JuceLibraryCode/SNEEZE_AU/PkgInfo
[ 58%] Building CXX object CMakeFiles/SNEEZE_AU.dir/Users/nathanbalducci/JUCE/modules/ju
ce_audio_plugin_client/juce_audio_plugin_client_AAX_utils.cpp.o
[ 59%] Building CXX object CMakeFiles/SNEEZE_AU.dir/Users/nathanbalducci/JUCE/modules/ju
ce_audio_plugin_client/juce_audio_plugin_client_ARA.cpp.o
[ 61%] Building CXX object CMakeFiles/SNEEZE_AU.dir/Users/nathanbalducci/JUCE/modules/ju
ce_audio_plugin_client/juce_audio_plugin_client_Standalone.cpp.o
[ 62%] Building CXX object CMakeFiles/SNEEZE_AU.dir/Users/nathanbalducci/JUCE/modules/ju
ce_audio_plugin_client/juce_audio_plugin_client_Unity.cpp.o
[ 64%] Building CXX object CMakeFiles/SNEEZE_AU.dir/Users/nathanbalducci/JUCE/modules/ju
ce_audio_plugin_client/juce_audio_plugin_client_AAX.mm.o
[ 66%] Building CXX object CMakeFiles/SNEEZE_AU.dir/Users/nathanbalducci/JUCE/modules/ju
ce_audio_plugin_client/juce_audio_plugin_client_AU_1.mm.o
[ 67%] Building CXX object CMakeFiles/SNEEZE_AU.dir/Users/nathanbalducci/JUCE/modules/ju
ce_audio_plugin_client/juce_audio_plugin_client_AU_2.mm.o
[ 69%] Building CXX object CMakeFiles/SNEEZE_AU.dir/Users/nathanbalducci/JUCE/modules/ju
ce_audio_plugin_client/juce_audio_plugin_client_AUv3.mm.o
[ 70%] Building CXX object CMakeFiles/SNEEZE_AU.dir/Users/nathanbalducci/JUCE/modules/ju
ce_audio_plugin_client/juce_audio_plugin_client_LV2.mm.o
[ 72%] Building CXX object CMakeFiles/SNEEZE_AU.dir/Users/nathanbalducci/JUCE/modules/ju
ce_audio_plugin_client/juce_audio_plugin_client_VST2.mm.o
[ 74%] Building CXX object CMakeFiles/SNEEZE_AU.dir/Users/nathanbalducci/JUCE/modules/ju
ce_audio_plugin_client/juce_audio_plugin_client_VST3.mm.o
[ 75%] Linking CXX CFBundle shared module SNEEZE_artefacts/AU/SNEEZE.component/Contents/
MacOS/SNEEZE
/Users/nathanbalducci/JUCE/SNEEZE/build/SNEEZE_artefacts/AU/SNEEZE.component: code has n
o resources but signature indicates they must be present
-- Replacing invalid signature with ad-hoc signature
/Users/nathanbalducci/JUCE/SNEEZE/build/SNEEZE_artefacts/AU/SNEEZE.component: replacing 
existing signature
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/Components/SNEEZE.component
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/Components/SNEEZE.component/
Contents
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/Components/SNEEZE.component/
Contents/_CodeSignature
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/Components/SNEEZE.component/
Contents/_CodeSignature/CodeResources
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/Components/SNEEZE.component/
Contents/MacOS
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/Components/SNEEZE.component/
Contents/MacOS/SNEEZE
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/Components/SNEEZE.component/
Contents/Info.plist
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/Components/SNEEZE.component/
Contents/PkgInfo
[ 75%] Built target SNEEZE_AU
[ 77%] Building CXX object CMakeFiles/SNEEZE_vst3_helper.dir/Users/nathanbalducci/JUCE/m
odules/juce_audio_plugin_client/VST3/juce_VST3ManifestHelper.mm.o
[ 79%] Linking CXX executable SNEEZE_vst3_helper
[ 79%] Built target SNEEZE_vst3_helper
[ 80%] Generating SNEEZE_artefacts/JuceLibraryCode/SNEEZE_VST3/PkgInfo
[ 82%] Building CXX object CMakeFiles/SNEEZE_VST3.dir/Users/nathanbalducci/JUCE/modules/
juce_audio_plugin_client/juce_audio_plugin_client_AAX_utils.cpp.o
[ 83%] Building CXX object CMakeFiles/SNEEZE_VST3.dir/Users/nathanbalducci/JUCE/modules/
juce_audio_plugin_client/juce_audio_plugin_client_ARA.cpp.o
[ 85%] Building CXX object CMakeFiles/SNEEZE_VST3.dir/Users/nathanbalducci/JUCE/modules/
juce_audio_plugin_client/juce_audio_plugin_client_Standalone.cpp.o
[ 87%] Building CXX object CMakeFiles/SNEEZE_VST3.dir/Users/nathanbalducci/JUCE/modules/
juce_audio_plugin_client/juce_audio_plugin_client_Unity.cpp.o
[ 88%] Building CXX object CMakeFiles/SNEEZE_VST3.dir/Users/nathanbalducci/JUCE/modules/
juce_audio_plugin_client/juce_audio_plugin_client_AAX.mm.o
[ 90%] Building CXX object CMakeFiles/SNEEZE_VST3.dir/Users/nathanbalducci/JUCE/modules/
juce_audio_plugin_client/juce_audio_plugin_client_AU_1.mm.o
[ 91%] Building CXX object CMakeFiles/SNEEZE_VST3.dir/Users/nathanbalducci/JUCE/modules/
juce_audio_plugin_client/juce_audio_plugin_client_AU_2.mm.o
[ 93%] Building CXX object CMakeFiles/SNEEZE_VST3.dir/Users/nathanbalducci/JUCE/modules/
juce_audio_plugin_client/juce_audio_plugin_client_AUv3.mm.o
[ 95%] Building CXX object CMakeFiles/SNEEZE_VST3.dir/Users/nathanbalducci/JUCE/modules/
juce_audio_plugin_client/juce_audio_plugin_client_LV2.mm.o
[ 96%] Building CXX object CMakeFiles/SNEEZE_VST3.dir/Users/nathanbalducci/JUCE/modules/
juce_audio_plugin_client/juce_audio_plugin_client_VST2.mm.o
[ 98%] Building CXX object CMakeFiles/SNEEZE_VST3.dir/Users/nathanbalducci/JUCE/modules/
juce_audio_plugin_client/juce_audio_plugin_client_VST3.mm.o
[100%] Linking CXX CFBundle shared module SNEEZE_artefacts/VST3/SNEEZE.vst3/Contents/Mac
OS/SNEEZE
/Users/nathanbalducci/JUCE/SNEEZE/build/SNEEZE_artefacts/VST3/SNEEZE.vst3: code has no r
esources but signature indicates they must be present
-- Replacing invalid signature with ad-hoc signature
/Users/nathanbalducci/JUCE/SNEEZE/build/SNEEZE_artefacts/VST3/SNEEZE.vst3: replacing exi
sting signature
removing moduleinfo.json
creating /Users/nathanbalducci/JUCE/SNEEZE/build/SNEEZE_artefacts//VST3/SNEEZE.vst3
/Users/nathanbalducci/JUCE/SNEEZE/build/SNEEZE_artefacts/VST3/SNEEZE.vst3: a sealed reso
urce is missing or invalid
-- Replacing invalid signature with ad-hoc signature
/Users/nathanbalducci/JUCE/SNEEZE/build/SNEEZE_artefacts/VST3/SNEEZE.vst3: replacing exi
sting signature
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents/_C
odeSignature
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents/_C
odeSignature/CodeResources
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents/Ma
cOS
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents/Ma
cOS/SNEEZE
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents/Re
sources
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents/Re
sources/moduleinfo.json
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents/In
fo.plist
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents/Pk
gInfo
[100%] Built target SNEEZE_VST3
bash-3.2$ make
[ 33%] Built target SNEEZE
[ 54%] Built target SNEEZE_Standalone
[ 75%] Built target SNEEZE_AU
[ 79%] Built target SNEEZE_vst3_helper
[100%] Built target SNEEZE_VST3
bash-3.2$ make RunRelease
make: *** No rule to make target `RunRelease'.  Stop.
bash-3.2$ make
[ 33%] Built target SNEEZE
[ 54%] Built target SNEEZE_Standalone
[ 75%] Built target SNEEZE_AU
[ 79%] Built target SNEEZE_vst3_helper
[100%] Built target SNEEZE_VST3
bash-3.2$ make RunRelease
make: *** No rule to make target `RunRelease'.  Stop.
bash-3.2$ make
make[2]: *** No rule to make target `CMakeFiles/SNEEZE.dir/depend'.  Stop.
make[1]: *** [CMakeFiles/SNEEZE.dir/all] Error 2
make: *** [all] Error 2
bash-3.2$ make 
make[2]: *** No rule to make target `CMakeFiles/SNEEZE.dir/depend'.  Stop.
make[1]: *** [CMakeFiles/SNEEZE.dir/all] Error 2
make: *** [all] Error 2
bash-3.2$ ls
cmake_install.cmake     compile_commands.json   Makefile
CMakeCache.txt          JUCE                    SNEEZE_artefacts
CMakeFiles              libs                    SNEEZE_vst3_helper
bash-3.2$ cd ./
bash-3.2$ ls
cmake_install.cmake     compile_commands.json   Makefile
CMakeCache.txt          JUCE                    SNEEZE_artefacts
CMakeFiles              libs                    SNEEZE_vst3_helper
bash-3.2$ cd ..
bash-3.2$ ls
build                   compile_commands.json   Makefile
CMakeLists.txt          libs                    Source
bash-3.2$ cd build
bash-3.2$ make
make[2]: *** No rule to make target `CMakeFiles/SNEEZE.dir/depend'.  Stop.
make[1]: *** [CMakeFiles/SNEEZE.dir/all] Error 2
make: *** [all] Error 2
bash-3.2$ make 
[  1%] Linking CXX static library SNEEZE_artefacts/libSNEEZE_SharedCode.a
[ 33%] Built target SNEEZE
[ 35%] Linking CXX executable SNEEZE_artefacts/Standalone/SNEEZE.app/Contents/MacOS/SNEE
ZE
[ 54%] Built target SNEEZE_Standalone
[ 56%] Linking CXX CFBundle shared module SNEEZE_artefacts/AU/SNEEZE.component/Contents/
MacOS/SNEEZE
/Users/nathanbalducci/JUCE/SNEEZE/build/SNEEZE_artefacts/AU/SNEEZE.component: code has n
o resources but signature indicates they must be present
-- Replacing invalid signature with ad-hoc signature
/Users/nathanbalducci/JUCE/SNEEZE/build/SNEEZE_artefacts/AU/SNEEZE.component: replacing 
existing signature
-- Destination /Users/nathanbalducci/Library/Audio/Plug-Ins/Components/SNEEZE.component 
exists, overwriting
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/Components/SNEEZE.component
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/Components/SNEEZE.component/
Contents
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/Components/SNEEZE.component/
Contents/_CodeSignature
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/Components/SNEEZE.component/
Contents/_CodeSignature/CodeResources
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/Components/SNEEZE.component/
Contents/MacOS
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/Components/SNEEZE.component/
Contents/MacOS/SNEEZE
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/Components/SNEEZE.component/
Contents/Info.plist
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/Components/SNEEZE.component/
Contents/PkgInfo
[ 75%] Built target SNEEZE_AU
[ 79%] Built target SNEEZE_vst3_helper
[ 80%] Linking CXX CFBundle shared module SNEEZE_artefacts/VST3/SNEEZE.vst3/Contents/Mac
OS/SNEEZE
/Users/nathanbalducci/JUCE/SNEEZE/build/SNEEZE_artefacts/VST3/SNEEZE.vst3: code has no r
esources but signature indicates they must be present
-- Replacing invalid signature with ad-hoc signature
/Users/nathanbalducci/JUCE/SNEEZE/build/SNEEZE_artefacts/VST3/SNEEZE.vst3: replacing exi
sting signature
removing moduleinfo.json
creating /Users/nathanbalducci/JUCE/SNEEZE/build/SNEEZE_artefacts//VST3/SNEEZE.vst3
-- Destination /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3 exists, ove
rwriting
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents/_C
odeSignature
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents/_C
odeSignature/CodeResources
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents/Ma
cOS
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents/Ma
cOS/SNEEZE
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents/Re
sources
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents/Re
sources/moduleinfo.json
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents/In
fo.plist
-- Installing: /Users/nathanbalducci/Library/Audio/Plug-Ins/VST3/SNEEZE.vst3/Contents/Pk
gInfo
[100%] Built target SNEEZE_VST3
bash-3.2$ make run
[ 61%] Built target SNEEZE
[100%] Built target SNEEZE_Standalone
[100%] Built target run
bash-3.2$ 
