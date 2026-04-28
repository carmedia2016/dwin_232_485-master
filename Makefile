CC=aarch64-linux-gnu-gcc
CXX=aarch64-linux-gnu-g++
CFLAGS=-I. -g
CXXFLAGS=-I. -g -std=c++11
DEPS = dgus_reg.h dgus.h dgus_util.h dgus_curve.h dgus_config.h dgus_control_text.h rtos.h simple_serial.h serial_config.h
_OBJ = dgus_lcd.o dgus_util.o dgus_control_curve.o dgus_control_text.o dgusii.o simple_serial.o serial_config.o main.o
ODIR=./

# 移除不存在的serialport库
LIBS=-lpthread

OBJ = $(patsubst %,$(ODIR)/%,$(_OBJ))

$(ODIR)/%.o: %.c $(DEPS)
	$(CC) -c -o $@ $< $(CFLAGS)

$(ODIR)/%.o: %.cpp $(DEPS)
	$(CXX) -c -o $@ $< $(CXXFLAGS)

dw_touth_screen: $(OBJ)
	$(CXX) -o $@ $^ $(CXXFLAGS) $(LIBS)

.PHONY: clean

clean:
	rm -f $(ODIR)/*.o *~ core dw_touth_screen