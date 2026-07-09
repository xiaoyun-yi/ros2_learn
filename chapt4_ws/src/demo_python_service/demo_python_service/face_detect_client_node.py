import rclpy
from rclpy.node import Node#和节点相关
from chapt4_interfaces.srv import FaceDetector#消息接口
from ament_index_python.packages import get_package_share_directory
from cv_bridge import CvBridge
import cv2
from rcl_interfaces.msg import Parameter, ParameterType, ParameterValue
from rcl_interfaces.srv import SetParameters

class FaceDetectNode(Node):
    def __init__(self):
        super().__init__('face_detect_client_node')
        self.client = self.create_client(FaceDetector, '/face_detect')#创建客户端
        self.bridge = CvBridge()#实例化
        self.test1_image_path = get_package_share_directory('demo_python_service') + '/resource/test1.jpg'
        self.get_logger().info(f"人脸客户端启动")
        self.image = cv2.imread(self.test1_image_path)

    def send_request(self):
        #判断服务是否可用，如果不可用则等待
        while self.client.wait_for_service(timeout_sec=1.0) is False:
            self.get_logger().info('Service not available, waiting again...')
        #构造request对象，并将图像数据转换为ROS消息格式，然后异步调用服务
        request = FaceDetector.Request()
        request.image = self.bridge.cv2_to_imgmsg(self.image)   
        #发送请求并等待响应 异步调用服务，返回一个future对象，然后使用rclpy.spin_until_future_complete()方法等待服务调用完成
        #future并没有包含响应结果，需要等待服务端处理完请求后，才能从future对象中获取响应结果
        future = self.client.call_async(request)
        rclpy.spin_until_future_complete(self, future)
        #在后台一边检测人脸，一边等待服务端处理完请求，避免阻塞主线程，提高程序的响应性和效率？？？第十章 多线程，回调函数
        response = future.result()#获取响应结果
        self.get_logger().info(f"图片中检测到的人脸数量: {response.number}，耗时: {response.use_time:.4f} 秒")
        #self.show_face_locations(response)#这边调用show_face_locations方法，将检测到的人脸位置绘制在图像上，并显示出来
        #将这个注释，避免阻塞，无法多次请求

    def call_set_parameters(self, parameters):
        #创建客户端，等待服务可用，然后构造请求对象并异步调用服务，最后等待服务调用完成并返回结果
        client = self.create_client(SetParameters, '/face_detect_node/set_parameters')
        while not client.wait_for_service(timeout_sec=1.0):
            self.get_logger().info('Waiting for set_parameters service...')
        #创建请求对象，并将参数列表赋值给请求对象的parameters属性，然后异步调用服务，等待服务调用完成并返回结果
        request = SetParameters.Request()
        request.parameters = parameters
        #异步调用服务，返回一个future对象，然后使用rclpy.spin_until_future_complete()方法等待服务调用完成
        future = client.call_async(request)
        rclpy.spin_until_future_complete(self, future)
        response=future.result()
        return response
    def update_detect_model(self,model):
        """
        根据传入的model参数，更新face_locations_model参数的值，并调用call_set_parameters方法更新参数
        """
        #创建参数对象
        param =Parameter()
        param.name = 'model'
        #创建参数值对象并赋值
        new_model_value = ParameterValue()
        new_model_value.type = ParameterType.PARAMETER_STRING #参数类型
        new_model_value.string_value = model
        param.value = new_model_value
        #调用call_set_parameters方法更新参数
        response = self.call_set_parameters([param])
        for result in response.results:
            if result.successful:
                self.get_logger().info(f"Successfully updated parameter: {param.name} to {model}")
            else:
                self.get_logger().error(f"Failed to update parameter: {param.name}") 

    def show_face_locations(self, response):
        for i in range(response.number):
            top = response.top[i]
            right = response.right[i]
            bottom = response.bottom[i]
            left = response.left[i]
            cv2.rectangle(self.image, (left, top), (right, bottom), (0, 255, 0), 2)

        cv2.imshow("Detected Faces", self.image)#显示图片
        cv2.waitKey(0)#阻塞 导致spin无法进行

def main(args=None):
    rclpy.init(args=args)
    node = FaceDetectNode()
    node.update_detect_model('cnn')  # 更新模型为 'cnn'
    node.send_request()
    node.update_detect_model('hog')  # 更新模型为 'hog'
    node.send_request()

    node.destroy_node()
    rclpy.shutdown()