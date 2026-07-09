import rclpy
from rclpy.node import Node#和节点相关
from chapt4_interfaces.srv import FaceDetector#消息接口
from ament_index_python.packages import get_package_share_directory
from cv_bridge import CvBridge
import cv2
import face_recognition
import time
from rcl_interfaces.msg import SetParametersResult

class FaceDetectNode(Node):
    def __init__(self):
        super().__init__('face_detect_node')
        self.bridge = CvBridge()#实例化
        self.service = self.create_service(FaceDetector, '/face_detect', self.detect_face_callback)#创建服务
        #参数包括 消息接口 服务名字 回调函数  回调函数作用是处理服务请求避免阻塞
        self.default_image_path = get_package_share_directory('demo_python_service') + '/resource/default.jpg'
        
        #声明和获取参数
        self.declare_parameter('upsample_times', 1)
        self.upsample_times = self.get_parameter('upsample_times').value
        self.declare_parameter('model', 'hog')
        self.model = self.get_parameter('model').value
        self.add_on_set_parameters_callback(self.parameter_callback)

    def parameter_callback(self, parameters):
        for parameter in parameters:
            self.get_logger().info(f"Parameter '{parameter.name}' changed to: {parameter.value}")
            if parameter.name == 'upsample_times':
                self.upsample_times = parameter.value
            if parameter.name == 'model':
                self.model = parameter.value
        return SetParametersResult(successful=True)


    def detect_face_callback(self, request, response):
        if request.image.data: #有图像的情况下
            cv_image = self.bridge.imgmsg_to_cv2(
                request.image)#用bridge转化
        else:
            cv_image = cv2.imread(self.default_image_path)#传入图像为空 使用默认图像
        start_time = time.time()
        self.get_logger().info("Starting face detection...")
        face_locations = face_recognition.face_locations(cv_image, number_of_times_to_upsample=self.upsample_times, model=self.model)
        end_time = time.time()
        response.use_time = end_time - start_time
        self.get_logger().info(f"Face detection took {response.use_time:.4f} seconds")
        response.number = len(face_locations)
        for top, right, bottom, left in face_locations:
            response.top.append(top)
            response.right.append(right)
            response.bottom.append(bottom)
            response.left.append(left)
        return response
    #将检测到的每个人脸位置坐标，分别存储到响应对象（response）的四个列表中，然后返回这个响应对象
    
def main(args=None):
    rclpy.init(args=args)
    node = FaceDetectNode()
    rclpy.spin(node)
    node.destroy_node()
    rclpy.shutdown()