package array;


public final class arr{
    private long _handle;   //c level handle

    static{
        System.loadLibrary("arrops_jni");
    }

    private native void setup_arr_handle(long len);

    public arr(long len){
        setup_arr_handle(len);
    }

    public native void cleanup();

    public native void fromarray(double []data);
    public native void toarray(double []data_dest);

    public native long len();
    public native double item(long idx);
    public native void setitem(long idx, double value);
}