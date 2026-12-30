CXX ?= g++
CXXFLAGS := -std=c++11 -O2 -Wall -Wextra -Werror

.PHONY: test demo clean
build:
	mkdir -p build
build/test_monitor: tests/test_monitor.cpp firmware/EdgePulse/monitor.h | build
	$(CXX) $(CXXFLAGS) tests/test_monitor.cpp -o $@
build/simulate: sim/simulate.cpp firmware/EdgePulse/monitor.h | build
	$(CXX) $(CXXFLAGS) sim/simulate.cpp -o $@
test: build/test_monitor
	./build/test_monitor
	python3 -m unittest discover -s tests -p 'test_*.py' -v
demo: build/simulate
	./build/simulate > build/telemetry.jsonl
	python3 tools/report.py build/telemetry.jsonl --output build/report.json
clean:
	rm -rf build
