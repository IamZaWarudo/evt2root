TARGET=evt2root

all: $(TARGET)

$(TARGET): CMakeLists.txt
	@if [ ! -d "./build" ]; then mkdir build; fi
	@cmake -S ./ -B ./build || cmake3 -S ./ -B ./build
	@cmake --build ./build --parallel 4
	@if [ ! -d "./bin" ]; then mkdir bin; fi
	@cp -p ./build/$(TARGET) ./bin/$(TARGET)
	@cp -p ./build/libEvt2RootDict_rdict.pcm ./bin/
	@cp -p ./build/libEvt2RootDict.rootmap ./bin/ 


clean:
	@echo "cleaning..."
	@if [ -d "./build" ]; then rm -rf build; fi
	@if [ -d "./bin" ]; then rm -rf bin; fi
