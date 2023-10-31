import qrcode
qr = qrcode.QRCode(
version=1,
error_correction=qrcode.constants.ERROR_CORRECT_L, 
box_size=20, 
border=4,
)
data = "电子科技大学"
qr.add_data(data.encode("utf-8"))
qr.make(fit=True)
img = qr.make_image(fill_color="black", back_color="pink")
img. show() 
#save("C:/Users/xyh/Desktop/qrcode.png")