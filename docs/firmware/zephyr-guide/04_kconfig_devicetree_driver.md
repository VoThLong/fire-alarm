# Chương 4: Kconfig, Devicetree và Driver Model

> **Mục tiêu học tập:**
> - Phân biệt một cách rành mạch, không thể nhầm lẫn giữa hai hệ thống cốt lõi của Zephyr: **Kconfig** và **Devicetree**.
> - Hiểu cú pháp của Devicetree, ý nghĩa của các thuộc tính `compatible`, `status`, `reg`, cùng các khái niệm `aliases` và `chosen`.
> - Hiểu kiến trúc mô hình trình điều khiển (Device Driver Model) của Zephyr qua cấu trúc `struct device`, con trỏ hàm API và hàm kiểm tra `device_is_ready()`.
> - Nắm vững mối quan hệ tương hỗ: Làm thế nào Devicetree và Kconfig phối hợp với nhau để sinh ra mã nguồn driver trong firmware.
>
> **Kiến thức cần có:**
> - Con trỏ cấu trúc trong C (`struct*`).
> - Con trỏ hàm trong C (`return_type (*func_ptr)(args)`).
> - Trình tiền xử lý C (`#define`, `#ifdef`, macro sinh mã).

---

## 1. Phân biệt Kconfig và Devicetree: Hai nửa của một ứng dụng

Người mới bắt đầu học Zephyr thường bị nhầm lẫn giữa vai trò của Kconfig (`prj.conf`) và Devicetree (`.dts`, `.overlay`). Sự nhầm lẫn này dẫn tới lỗi kinh điển: cấu hình một đằng nhưng hệ điều hành không nhận ra phần cứng, hoặc viết code gọi driver nhưng biên dịch bị báo lỗi thiếu hàm liên kết.

Quy tắc ghi nhớ vàng:

> [!IMPORTANT]
> - **Devicetree** trả lời câu hỏi: **PHẦN CỨNG NÀO ĐANG TỒN TẠI VÀ ĐƯỢC ĐẤU NỐI RA SAO?** (What hardware exists and how is it connected?)
> - **Kconfig** trả lời câu hỏi: **TÍNH NĂNG PHẦN MỀM NÀO ĐƯỢC BIÊN DỊCH VÀO BẢN BUILD?** (What software features and drivers should be built?)

### Bảng đối chiếu thực tế trong dự án

| Vấn đề kỹ thuật | Công cụ quyết định | Tệp tin áp dụng |
| :--- | :---: | :--- |
| Bo RAK3172 dùng chân nào làm chân điều khiển còi báo cháy? | **Devicetree** | [rak3172/boards/rak3172.overlay](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/boards/rak3172.overlay) |
| Chip vô tuyến LoRa nằm ở bus SPI nào, chân ngắt IRQ là chân nào? | **Devicetree** | `zephyr/boards/.../rak3172.dts` |
| Có biên dịch ngăn xếp mạng LoRaWAN vào firmware hay không? | **Kconfig** | [rak3172/prj.conf](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/prj.conf) (`CONFIG_LORAWAN=y`) |
| Kích thước bộ nhớ ngăn xếp Main Thread là bao nhiêu byte? | **Kconfig** | [rak3172/prj.conf](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/prj.conf) (`CONFIG_MAIN_STACK_SIZE=2048`) |
| Subsystem lưu trữ NVS có được kích hoạt để lưu DevNonce không? | **Kconfig** | [rak3172/prj.conf](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/prj.conf) (`CONFIG_SETTINGS_NVS=y`) |

---

## 2. Devicetree (Cây thiết bị)

Devicetree là một cấu trúc dữ liệu dạng cây phân cấp (kế thừa từ tiêu chuẩn Open Firmware) dùng để mô tả topo phần cứng của hệ thống.

### 2.1. Cấu trúc một nút (Node) trong Devicetree

Một nút trong cây biểu diễn một thành phần phần cứng (ví dụ: một bus SPI, một chân GPIO, hoặc một cảm biến nhiệt độ).

```dts
/ {
    /* Nút gốc (Root Node) */
    aliases {
        lora0 = &lora;   /* Tạo bí danh lora0 trỏ tới nút lora */
    };

    soc {
        /* Nút đại diện cho vi điều khiển */
        spi1: spi@40013000 {
            status = "okay";
            
            /* Chip vô tuyến SX1262 gắn trên bus SPI1 */
            lora: sx1262@0 {
                compatible = "semtech,sx1262";
                reg = <0>;                         /* Chip Select 0 */
                reset-gpios = <&gpioa 11 GPIO_ACTIVE_LOW>;
                dio1-gpios  = <&gpiob 1 GPIO_ACTIVE_HIGH>;
                status = "okay";
            };
        };
    };
};
```

### 2.2. Các thuộc tính quan trọng nhất của Node

1. **`compatible` (Chuỗi tương thích):**  
   Đây là thuộc tính quan trọng nhất của mọi node! Nó chỉ định chính xác driver phần mềm nào sẽ được ghép cặp (bind) với phần cứng này. Chuỗi có dạng `"<vendor>,<model>"`.  
   Ví dụ: `"semtech,sx1262"` hoặc `"st,stm32wl-subghz-radio"`. Khi hệ thống build nhìn thấy chuỗi này, nó sẽ tìm driver C tương ứng có khai báo hỗ trợ chuỗi đó.
2. **`status`:**  
   Quy định trạng thái của thiết bị: `"okay"` (thiết bị đang hoạt động, hãy sinh mã cho nó) hoặc `"disabled"` (bỏ qua thiết bị này, không biên dịch driver).
3. **`reg` (Thanh ghi / Địa chỉ):**  
   Địa chỉ cơ sở của thanh ghi bộ nhớ (nếu là ngoại vi on-chip), hoặc địa chỉ I2C (ví dụ: `0x48`), hoặc chân Chip-Select (CS) của bus SPI.
4. **`aliases` (Bí danh):**  
   Giúp lập trình viên gán một cái tên ngắn gọn, dễ nhớ cho một nút phần cứng phức tạp.  
   Trong cả hai ứng dụng của dự án:
   - [rak3172/src/main.c](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/src/main.c#L25):
     ```c
     const struct device *radio = DEVICE_DT_GET(DT_ALIAS(lora0));
     ```
   - [rak11720/src/main.c](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/src/main.c#L103):
     ```c
     const struct device *radio = DEVICE_DT_GET(DT_ALIAS(lora0));
     ```
   Cả hai bo mạch hoàn toàn khác nhau về phần cứng (một bên là STM32WL tích hợp, một bên là Ambiq nối SX1262 rời qua SPI), nhưng nhờ có bí danh `DT_ALIAS(lora0)`, mã nguồn C của cả hai ứng dụng đều có thể truy cập đối tượng thiết bị vô tuyến một cách nhất quán!

---

## 3. Kconfig (Cấu hình tính năng phần mềm)

Kconfig là ngôn ngữ cấu hình dạng menu cho phép lập trình viên chọn lọc các khối mã nguồn C sẽ được biên dịch vào firmware.

### 3.1. Cơ chế phụ thuộc (Dependencies) trong Kconfig
Một tùy chọn Kconfig có thể phụ thuộc (`depends on`) hoặc tự động kéo theo (`select`) các tùy chọn khác.
Ví dụ: Bạn không thể bật `CONFIG_LORAWAN=y` nếu chưa bật `CONFIG_LORA=y`.

Trong file [rak3172/prj.conf](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/prj.conf#L3-L7), cấu hình LoRaWAN được thiết lập như sau:
```ini
# Bật lớp điều khiển vật lý LoRa
CONFIG_LORA=y

# Chọn backend thực thi là thư viện LoRaMac-node của Semtech
CONFIG_LORA_MODULE_BACKEND_LORAMAC_NODE=y

# Bật hệ thống con LoRaWAN cấp cao của Zephyr
CONFIG_LORAWAN=y

# Chọn dải tần số khu vực AS923
CONFIG_LORAWAN_REGION_AS923=y
```

### 3.2. Quá trình sinh mã tiền xử lý
Khi chạy build, hệ thống Kconfig đọc toàn bộ file `prj.conf` và các phụ thuộc của Zephyr core, sau đó sinh ra một tệp tiêu đề C bí mật mang tên `autoconf.h` trong thư mục build (`build/zephyr/include/generated/zephyr/autoconf.h`). Tệp này biến mọi tùy chọn thành các macro tiền xử lý:
```c
#define CONFIG_LORA 1
#define CONFIG_LORAWAN 1
#define CONFIG_MAIN_STACK_SIZE 2048
```
Nhờ đó, mã nguồn C có thể sử dụng các chỉ thị `#if IS_ENABLED(CONFIG_LORAWAN)` để bật hoặc tắt các khối lệnh một cách linh hoạt.

---

## 4. Mô hình Trình điều khiển (Device Driver Model)

Trong Zephyr, mọi thiết bị ngoại vi (được định nghĩa trong Devicetree và có driver tương ứng trong Kconfig) đều được trừu tượng hóa bằng một đối tượng kiểu **`struct device`**.

### 4.1. Giải phẫu cấu trúc `struct device`

Cấu trúc này được định nghĩa tĩnh tại compile-time và lưu trữ trong bộ nhớ Flash (Read-Only) để tiết kiệm RAM:

```c
struct device {
    const char *name;         /* Tên định danh của thiết bị */
    const void *config;       /* Cấu hình phần cứng cố định (địa chỉ thanh ghi, số chân ngắt) */
    const void *api;          /* Bảng con trỏ hàm API để thao tác với thiết bị */
    void *data;               /* Vùng nhớ RAM động riêng của driver (lưu trạng thái, bộ đệm) */
};
```

### 4.2. Bảng con trỏ hàm API (VOP - Virtual Operation Pointer)
Thay vì ứng dụng gọi trực tiếp các hàm thanh ghi, mỗi loại thiết bị trong Zephyr đều có một bộ giao diện chuẩn. Ví dụ đối với driver LoRa, cấu trúc API chứa các con trỏ hàm:
```c
struct lora_driver_api {
    int (*config)(const struct device *dev, struct lora_modem_config *config);
    int (*send)(const struct device *dev, uint8_t *data, uint32_t data_len);
    int (*recv)(const struct device *dev, uint8_t *data, uint8_t size, k_timeout_t timeout, int16_t *rssi, int8_t *snr);
    ...
};
```
Khi ứng dụng gọi hàm cấp cao `lora_send(dev, data, len)`, hàm này thực chất chỉ làm nhiệm vụ lấy bảng hàm từ thiết bị:
```c
static inline int lora_send(const struct device *dev, uint8_t *data, uint32_t data_len)
{
    const struct lora_driver_api *api = (const struct lora_driver_api *)dev->api;
    return api->send(dev, data, data_len);
}
```
Nhờ cơ chế này, mã nguồn ứng dụng hoàn toàn không bị ràng buộc với bất kỳ con chip cụ thể nào!

### 4.3. Kiểm tra thiết bị đã sẵn sàng: `device_is_ready()`

Một nguyên tắc vàng trong lập trình Zephyr: **Luôn kiểm tra `device_is_ready()` trước khi sử dụng bất kỳ thiết bị nào.**

Xem mã nguồn [rak3172/src/main.c](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/src/main.c#L26-L29):
```c
const struct device *radio = DEVICE_DT_GET(DT_ALIAS(lora0));

if (!device_is_ready(radio)) {
    printk("ERROR: radio not ready\n");
    return 0;
}
```
Hàm `device_is_ready()` kiểm tra hai điều kiện:
1. Con trỏ `radio` có trỏ tới một đối tượng `struct device` hợp lệ hay không.
2. Hàm khởi tạo tự động của driver (`init()` được đăng ký qua `DEVICE_DT_DEFINE`) trong chuỗi khởi động trước `main()` có trả về mã thành công `0` hay không.  
Nếu ngoại vi bị mất xung nhịp, chân reset bị kẹt hoặc chip vô tuyến không phản hồi qua bus SPI, `device_is_ready()` sẽ trả về `false`, giúp ứng dụng phát hiện sự cố sớm và không bị rơi vào trạng thái treo cứng (HardFault).

---

## 5. Mối liên kết tay ba lúc Build và Runtime

Làm thế nào ba thành phần này khớp lại với nhau thành một khối hoàn chỉnh? Hãy theo dõi sơ đồ sau:

```mermaid
flowchart TD
    DTS["Devicetree (*.dts, *.overlay)<br/>lora: sx1262@0 {<br/>  compatible = 'semtech,sx1262';<br/>  reg = <0>;<br/>};"]
    Kconf["Kconfig (prj.conf)<br/>CONFIG_LORA=y<br/>CONFIG_LORA_BASICS_MODEM=y"]

    DTC["Devicetree Compiler (DTC)"]
    KCONF_TOOL["Kconfig Generator"]

    DTS --> DTC
    Kconf --> KCONF_TOOL

    DTC_GEN["zephyr.dts & devicetree_generated.h<br/>(Tạo macro DT_NODELABEL, DT_ALIAS)"]
    KCONF_GEN["autoconf.h<br/>(Tạo macro CONFIG_LORA 1)"]

    DTC --> DTC_GEN
    KCONF_TOOL --> KCONF_GEN

    subgraph CompileTime ["Biên dịch mã nguồn C của Trình điều khiển (Driver)"]
        SRC["driver_sx1262.c<br/>DEVICE_DT_DEFINE(node, init_fn, ...)<br/>Sinh ra static const struct device dev_lora"]
        DTC_GEN --> SRC
        KCONF_GEN --> SRC
    end

    subgraph RunTime ["Thời điểm ứng dụng thực thi (Runtime)"]
        APP["rak3172/src/main.c<br/>DEVICE_DT_GET(DT_ALIAS(lora0))"]
        SRC -->|"Trả về địa chỉ con trỏ Flash của"| APP
        APP --> CHK{"device_is_ready(radio)?"}
        CHK -- "True" --> OK["lorawan_join() / smtc_modem_init()"]
        CHK -- "False" --> ERR["Báo lỗi phần cứng / Dừng an toàn"]
    end
```

Nếu một trong ba chân kiềng bị thiếu:
- **Có DTS node nhưng thiếu Kconfig driver:** Hệ thống sinh mã Devicetree thành công, nhưng không có file C nào biên dịch driver đó -> Khi gọi `DEVICE_DT_GET()` sẽ báo lỗi liên kết (undefined reference).
- **Có Kconfig driver nhưng thiếu DTS node:** Driver được biên dịch nhưng macro `DEVICE_DT_DEFINE` không tìm thấy phần cứng tương ứng -> Không có đối tượng `struct device` nào được tạo ra trong Flash.
- **Có cả DTS và Kconfig nhưng phần cứng thực tế hỏng:** Build hoàn toàn thành công, nhưng khi chạy hàm `device_is_ready()` sẽ trả về `false`.

---

## 6. Tóm tắt chương

- **Devicetree** mô tả phần cứng thực tế (chân GPIO, địa chỉ thanh ghi, kênh ngắt, thuộc tính `compatible` kết nối phần cứng với driver).
- **Kconfig** lựa chọn tính năng và mã nguồn phần mềm cần biên dịch (sinh ra các macro `CONFIG_*` trong `autoconf.h`).
- **Mô hình Driver Zephyr** quản lý ngoại vi thông qua cấu trúc `struct device` bất biến đặt trong bộ nhớ Flash và giao tiếp qua bảng con trỏ hàm API thống nhất.
- **Bí danh `DT_ALIAS(lora0)`** cho phép mã nguồn C của cả hai ứng dụng `rak3172/` và `rak11720/` truy cập vào chip vô tuyến với cùng một cú pháp dù bên dưới là hai dòng phần cứng khác biệt.
- **Hàm `device_is_ready()`** là chốt chặn an toàn bắt buộc phải gọi trước khi sử dụng bất kỳ driver nào trong `main()`.

---

## 7. Câu hỏi tự kiểm tra

<details>
<summary><b>Câu 1: Một bạn sinh viên khai báo node cảm biến nhiệt độ I2C trong tệp `app.overlay` nhưng quên không bật `CONFIG_SENSOR=y` và `CONFIG_I2C=y` trong `prj.conf`. Hiện tượng gì sẽ xảy ra khi biên dịch hoặc nạp code?</b></summary>

**Đáp án:**  
Khi biên dịch, trình biên dịch Devicetree vẫn dịch tệp overlay thành công. Tuy nhiên, do Kconfig không bật subsystem sensor và driver I2C tương ứng, mã nguồn điều khiển cảm biến không được đưa vào chuỗi biên dịch C. Khi ứng dụng gọi các hàm liên quan đến driver đó hoặc gọi macro lấy thiết bị, trình liên kết (linker) sẽ báo lỗi thiếu hàm (`undefined reference to ...`), hoặc nếu chỉ lấy con trỏ thì `device_is_ready()` sẽ luôn trả về `false` lúc chạy.
</details>

<details>
<summary><b>Câu 2: Thuộc tính `compatible` trong một node Devicetree có ý nghĩa gì và cú pháp chuẩn của nó như thế nào?</b></summary>

**Đáp án:**  
Thuộc tính `compatible` dùng để chỉ định chính xác trình điều khiển phần mềm (driver) sẽ đảm nhận điều khiển phần cứng này. Chuỗi có cú pháp chuẩn là `"<nhà_sản_xuất>,<tên_sản_phẩm>"` (ví dụ: `"st,stm32wl-subghz-radio"` hoặc `"semtech,sx1262"`). Hệ thống build sẽ đối chiếu chuỗi này với khai báo trong các file driver của Zephyr để nạp đúng mã nguồn điều khiển.
</details>

<details>
<summary><b>Câu 3: Tại sao cấu trúc `struct device` trong Zephyr lại được khai báo là biến hằng số (`const`) và lưu trữ trong bộ nhớ Flash thay vì RAM?</b></summary>

**Đáp án:**  
Để tiết kiệm tối đa bộ nhớ RAM vốn rất hạn hẹp trên các vi điều khiển nhúng. Cấu hình phần cứng (như địa chỉ thanh ghi, số hiệu chân ngắt) và bảng con trỏ hàm API của driver là những thông tin cố định không bao giờ thay đổi trong suốt quá trình chạy máy, do đó đặt chúng trong bộ nhớ Flash (ROM) là thiết kế tối ưu nhất.
</details>

<details>
<summary><b>Câu 4: Trong hai ứng dụng `rak3172/` và `rak11720/`, đoạn mã nào thể hiện sự trừu tượng hóa của Devicetree khi lấy thiết bị chip vô tuyến?</b></summary>

**Đáp án:**  
Cả hai ứng dụng đều sử dụng chung một dòng mã:  
`const struct device *radio = DEVICE_DT_GET(DT_ALIAS(lora0));`  
(Xem tại [rak3172/src/main.c](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak3172/src/main.c#L25) và [rak11720/src/main.c](file:///home/dashtrad/Documents/fire-alarm_lorawan/firmware/rak11720/src/main.c#L103)). Dù bo mạch RAK3172 dùng radio nội STM32WL và bo RAK11720 dùng chip ngoại vi SX1262, cả hai đều được gán bí danh `lora0` trong Devicetree nên mã nguồn ứng dụng hoàn toàn độc lập với chi tiết phần cứng.
</details>

---

## 8. Tài liệu tham khảo chính thức (Zephyr 4.4.0)

- [Introduction to Devicetree](https://docs.zephyrproject.org/4.4.0/build/dts/intro.html)
- [Devicetree API Reference](https://docs.zephyrproject.org/4.4.0/build/dts/api-usage.html)
- [Kconfig Configuration System](https://docs.zephyrproject.org/4.4.0/build/kconfig/index.html)
- [Zephyr Device Driver Model](https://docs.zephyrproject.org/4.4.0/kernel/services/device_mgmt/index.html)

---

| [← Chương 3: Workspace và cấu trúc ứng dụng](03_workspace_va_cau_truc_ung_dung.md) | [Mục lục tổng quan](README.md) | [Chương 5: Các cơ chế kernel thường dùng →](05_cac_co_che_kernel.md) |
| :--- | :---: | ---: |
