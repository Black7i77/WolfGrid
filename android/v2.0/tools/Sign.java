import java.io.File;
import java.io.FileInputStream;
import java.security.KeyStore;
import java.security.PrivateKey;
import java.security.cert.X509Certificate;
import java.util.Collections;
import com.android.apksig.ApkSigner;
import com.android.apksig.ApkVerifier;
public final class Sign {
    public static void main(String[] args) throws Exception {
        char[] pass=System.getenv("WG_PASSWORD").toCharArray();
        KeyStore ks=KeyStore.getInstance("PKCS12");
        try(FileInputStream stream=new FileInputStream(args[0])){ks.load(stream,pass);}
        X509Certificate cert=(X509Certificate)ks.getCertificate("wolfgrid");
        PrivateKey key=(PrivateKey)ks.getKey("wolfgrid",pass);
        ApkSigner.SignerConfig config=new ApkSigner.SignerConfig.Builder("WolfGrid",key,Collections.singletonList(cert)).build();
        File dest=new File(args[2]);
        new ApkSigner.Builder(Collections.singletonList(config)).setInputApk(new File(args[1])).setOutputApk(dest)
          .setMinSdkVersion(26).setV1SigningEnabled(true).setV2SigningEnabled(true)
          .setV3SigningEnabled(true).setV4SigningEnabled(false).build().sign();
        ApkVerifier.Result result=new ApkVerifier.Builder(dest).setMinCheckedPlatformVersion(26).build().verify();
        if(!result.isVerified()||!result.getSignerCertificates().contains(cert))throw new Exception(result.getErrors().toString());
        System.out.println("Signature verified. v2="+result.isVerifiedUsingV2Scheme()+" v3="+result.isVerifiedUsingV3Scheme());
    }
}
