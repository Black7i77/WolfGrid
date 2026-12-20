package studio.wolf.wolfgrid2;
final class Reading {
    static String rate(long before,long after,long millis){
        if(before<0||after<before||millis<=0)return "null";
        return Long.toString(Math.round((after-before)*1000.0/millis));
    }
    static String quote(String s){
        StringBuilder out=new StringBuilder("\"");
        for(int i=0;i<s.length();i++){
            char c=s.charAt(i);
            if(Character.isLetterOrDigit(c)&&c<128)out.append(c);
            else out.append("\\u").append(Integer.toHexString(c+65536).substring(1));
        }
        return out.append('"').toString();
    }
}
