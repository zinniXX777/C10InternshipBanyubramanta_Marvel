import rclpy
from rclpy.node import Node
from sensor_msgs.msg import CompressedImage
import numpy as np
import cv2


class QrScanner(Node):
    def __init__(self):
        super().__init__('qr_scanner')
        # Ganti nama topik sesuai hasil: ros2 topic list | grep -i cam
        self.sub = self.create_subscription(
            CompressedImage,
            '/front_camera/image_raw/compressed',
            self.on_image,
            10,
        )
        self.detector = cv2.QRCodeDetector()
        self.last_qr = None
        self.get_logger().info('QR Scanner aktif...')

    def on_image(self, msg: CompressedImage):
        np_arr = np.frombuffer(msg.data, np.uint8)
        frame = cv2.imdecode(np_arr, cv2.IMREAD_COLOR)
        if frame is None:
            return

        data, bbox, _ = self.detector.detectAndDecode(frame)
        if data:
            if data != self.last_qr:
                self.get_logger().info(f'QR terdeteksi: {data}')
                self.last_qr = data
            # Gambar kotak di sekitar QR
            if bbox is not None:
                pts = bbox.astype(int).reshape(-1, 2)
                for i in range(len(pts)):
                    cv2.line(frame, tuple(pts[i]), tuple(pts[(i + 1) % len(pts)]), (0, 255, 0), 2)

        cv2.imshow('QR Scanner', frame)
        cv2.waitKey(1)


def main():
    rclpy.init()
    node = QrScanner()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    cv2.destroyAllWindows()
    node.destroy_node()
    rclpy.shutdown()


if __name__ == '__main__':
    main()
