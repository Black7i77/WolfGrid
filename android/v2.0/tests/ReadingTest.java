package studio.wolf.wolfgrid2;
public final class ReadingTest {
    public static void main(String[] args) {
        assert Reading.rate(-1,9999,1000).equals("null");
        assert Reading.rate(1234,1200,1000).equals("null");
        assert Reading.rate(1234,3400,0).equals("null");
        assert Reading.rate(600,600,1200).equals("0");
        assert Reading.rate(600,3900,1500).equals("2200");
        assert Reading.quote("A\"<x>").equals("\"A\\u0022\\u003cx\\u003e\"");
        System.out.println("Reading checks passed.");
    }
}
