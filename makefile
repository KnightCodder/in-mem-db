SRC_FILES := $(wildcard *.cpp)

APP = in-mem-db

in-mem-db: $(SRC_FILES)
	g++ $(SRC_FILES) -o $(APP)

clean:
	rm $(APP)

.PHONY: clean