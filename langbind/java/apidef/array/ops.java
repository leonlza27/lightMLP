package array;
import array.arr;

public class ops{
    static{
        System.loadLibrary("arrops_jni");
    }
    public static boolean usemt = false;

    public native static void vadd(arr arr1, arr arr2, arr arrout);
    public native static void vsub(arr arr1, arr arr2, arr arrout);
    public native static void vscale(arr arr1, double scale, arr arrout);
    public native static void vmul(arr arr1, arr arr2, arr arrout);
    public native static void mmul(arr arr1, arr arr2, long m, long k, long n, arr arrout);
    public native static void mtpose(arr arrin, long m, long n, arr arrout);
}