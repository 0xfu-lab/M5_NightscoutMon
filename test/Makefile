# Host tests for the firmware parts that do not need the hardware: the Home Assistant reader,
# the Minimed style page, the configuration and the web pages. The M5Stack and Arduino APIs are
# replaced by the stand-ins in mocks/, so this builds with a plain g++ (also under CI).
#
#   make test      build and run all test programs (AddressSanitizer + UBSan)
#   make lint      compile the new sources with -Wall -Wextra -Werror
#   make preview   render the Minimed page as PNG files in build/ (needs python3 and Pillow)
#   make clean

CXX            ?= g++
ARDUINOJSON_REPO ?= https://github.com/bblanchon/ArduinoJson
ARDUINOJSON_TAG  ?= v6.21.5

ROOT     := ..
JSON_INC := deps/ArduinoJson/src
DEFS     := -DARDUINO=10819 -DARDUINOJSON_ENABLE_ARDUINO_STREAM=0 -DARDUINOJSON_ENABLE_ARDUINO_PRINT=0
INCLUDES := -Imocks -I$(JSON_INC) -I$(ROOT)
SAN      := -fsanitize=address,undefined -fno-sanitize-recover=undefined
CXXFLAGS := -std=c++17 -g $(SAN) $(DEFS) $(INCLUDES) -w

# the sources under test
READER_UI := $(ROOT)/HAClient.cpp $(ROOT)/UIMinimed.cpp
WEB       := $(ROOT)/IniFile.cpp $(ROOT)/M5NSconfig.cpp $(ROOT)/M5NSWebConfig.cpp
HEADERS   := $(wildcard mocks/*.h) $(wildcard $(ROOT)/*.h)

.PHONY: test lint preview clean deps
# run one test program: show its output without the noise, but fail if the program failed
# (a plain pipe through grep would hide the exit code of the program)
define run_test
	@cd build && { ASAN_OPTIONS=detect_leaks=0 ./$(1) > $(1).log 2>&1; status=$$?; grep -v '^\[ser\]\|^\[http\]\|^addErrorLog\|ESP.restart' $(1).log; exit $$status; }
endef

test: build/reader_ui build/hardening build/web
	$(call run_test,reader_ui)
	$(call run_test,hardening)
	$(call run_test,web)

deps: $(JSON_INC)/ArduinoJson.h
$(JSON_INC)/ArduinoJson.h:
	git clone --quiet --depth 1 --branch $(ARDUINOJSON_TAG) $(ARDUINOJSON_REPO) deps/ArduinoJson

build/reader_ui: test_reader_and_ui.cpp mock.cpp $(READER_UI) $(HEADERS) $(JSON_INC)/ArduinoJson.h
	@mkdir -p build
	ASAN_OPTIONS=detect_leaks=0 $(CXX) $(CXXFLAGS) test_reader_and_ui.cpp mock.cpp $(READER_UI) -o $@
build/hardening: test_hardening.cpp mock.cpp $(READER_UI) $(HEADERS) $(JSON_INC)/ArduinoJson.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) test_hardening.cpp mock.cpp $(READER_UI) -o $@
build/web: test_web.cpp mock.cpp $(WEB) $(HEADERS) $(JSON_INC)/ArduinoJson.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) test_web.cpp mock.cpp $(WEB) -o $@

# strict warnings for the sources that are new; the existing firmware files are not compiled with them
lint: $(JSON_INC)/ArduinoJson.h
	$(CXX) -std=c++17 -fsyntax-only -Wall -Wextra -Werror -Wno-unused-parameter $(DEFS) $(INCLUDES) $(READER_UI)

preview: build/reader_ui
	cd build && ASAN_OPTIONS=detect_leaks=0 ./reader_ui > /dev/null
	python3 render_preview.py build

clean:
	rm -rf build
