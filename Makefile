.PHONY: all RunRelease RunDebug clean

all:
	cmake --build build

RunRelease:
	cmake --build build --config Release && \
	build/SNEEZE_artefacts/Standalone/SNEEZE.app/Contents/MacOS/SNEEZE

RunDebug:
	cmake --build build --config Debug && \
	build/SNEEZE_artefacts/Standalone/SNEEZE.app/Contents/MacOS/SNEEZE

clean:
	cmake --build build --target clean
