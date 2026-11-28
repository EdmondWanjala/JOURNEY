import serial
import csv
import time
from datetime import datetime

# Configuration - Update COM_PORT to match your Arduino (e.g., 'COM3' on Windows, '/dev/ttyUSB0' or '/dev/cu.usbmodem...' on Mac/Linux)
COM_PORT = 'COM6'
BAUD_RATE = 9600
CSV_FILENAME = 'room_data.csv'

def main():
    print(f"Connecting to {COM_PORT} at {BAUD_RATE} baud...")
    try:
        ser = serial.Serial(COM_PORT, BAUD_RATE, timeout=2)
        time.sleep(2)  # Wait for Arduino auto-reset to complete
    except serial.SerialException as e:
        print(f"Error opening serial port: {e}")
        return

    print(f"Logging data to {CSV_FILENAME}. Press Ctrl+C to stop.\n")

    with open(CSV_FILENAME, mode='a', newline='') as file:
        writer = csv.writer(file)
        
        # Write header if file is empty
        if file.tell() == 0:
            writer.writerow(["Timestamp", "Uptime_s", "Temperature_C", "Humidity_Pct", "Light_Pct", "Distance_cm"])

        try:
            while True:
                if ser.in_waiting > 0:
                    line = ser.readline().decode('utf-8', errors='ignore').strip()
                    
                    # Skip empty lines or Arduino's startup header
                    if not line or line.startswith("Uptime_s"):
                        continue
                    
                    parts = line.split(',')
                    if len(parts) == 5:
                        timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
                        row = [timestamp] + parts
                        
                        writer.writerow(row)
                        file.flush()  # Ensure data is written immediately
                        print(f"[{timestamp}] Uptime: {parts[0]}s | Temp: {parts[1]}°C | Hum: {parts[2]}% | Light: {parts[3]}% | Dist: {parts[4]}cm")
                        
        except KeyboardInterrupt:
            print("\nLogging stopped by user.")
        finally:
            ser.close()
            print("Serial connection closed.")

if __name__ == "__main__":
    main()