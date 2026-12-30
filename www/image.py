import sys
sys.stdout.buffer.write(b"Content-Type: image/jpeg\r\n\r\n")
sys.stdout.buffer.write(open("cat.jpg", "rb").read())