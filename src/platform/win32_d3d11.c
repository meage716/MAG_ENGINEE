// D3D11 cizici (Asama 22.3): yazilim cizicisiyle ayni kare komut listesini (mag_frame) isler. game_api.c sonunda birlesir;
// motorun goruntu, font ve liste yapilarini dogrudan okur.
// - Dikdortgen ve tam sayi katli olcekli resim yazilim cizicisiyle ayni pikselleri kapsar (tam sayi kirpma kurallari CPU'da).
// - Metin: motorun kendi glif cizimi alfa maskesi uretir (TTF alfa, 5x7 dikdortgen); maske dokusu onbellekte, rengi kose rengi.
// - Donen resim ve kararma esdeger ama kayan nokta yuvarlamasiyla birkac piksel/birim farkli olabilir (testte tolerans).
// - Cihaz kaybi (DEVICE_REMOVED/RESET): cihaz yeniden kurulur; kurulamazsa yazilim cizicisine dusulur (MagGpuActive false).
// Hedef: liste her zaman oyun tamponu boyutunda ekransiz dokuya cizilir. Pencerede bu doku takas zincirine (pencere boyutu)
// Engine_ViewRect dikdortgeniyle nokta ornekleyerek aktarilir (oran korunur, "upscale integer" tam sayi kat; 22.4a).
// Gorunum (22.4a): LOOK komutundan once cizilenler ara sahne dokusuna gider; son islem golgelendiricisi (piksel, LUT, vinyet,
// gren; look.c MagLookPixels ile ayni hesap) sonucu hedefe yazar, arayuz hedefin ustune cizilir.
// Pencere yokken geri okuma (testler).
#define COBJMACROS
#include <d3d11.h>
#include <d3dcompiler.h>
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "user32.lib") // GetClientRect (pencere boyutu)
typedef struct {
    f32 x, y, u, v, r, g, b, a, o; // o: gorunurluk (komutun saydamligi; kucultmede renk yeri dolu oldugundan ayri)
} MagGpuVertex;
enum { MAG_GPU_TEXTS = 256, MAG_GPU_VERTICES = 6 * MAG_FRAME_LIMIT };
typedef struct {
    uint64_t key;
    int font, w, h, x, y, used;
    f32 scale;
    ID3D11ShaderResourceView* view;
    ID3D11Texture2D* texture;
} MagGpuText;
static struct {
    bool active, windowed, warp, lost_test, no_device_test, failed;
    int width, height, recreated, frames;
    char error[160];
    HWND window;
    ID3D11Device* device;
    ID3D11DeviceContext* context;
    IDXGISwapChain* swap;
    ID3D11Texture2D* target;
    ID3D11RenderTargetView* rtv;
    ID3D11Texture2D* staging;
    ID3D11ShaderResourceView* target_srv;
    ID3D11Texture2D* scene;
    ID3D11RenderTargetView* scene_rtv;
    ID3D11ShaderResourceView* scene_srv;
    ID3D11RenderTargetView* back_rtv;
    ID3D11PixelShader* post_ps;
    ID3D11PixelShader* vision_ps; // Eksikler 19
    ID3D11PixelShader* area_ps; // kucultulen piksel sanati (images.c MagSampleSmooth ile ayni hesap)
    ID3D11Buffer* post_cb;
    ID3D11Texture2D* shade; // isik basina isin uzakliklari (light_walls.c)
    ID3D11ShaderResourceView* shade_srv;
    ID3D11Texture2D* relief; // karedeki kabartinin egim tamponu (relief.c); ilk gerektiginde
    ID3D11ShaderResourceView* relief_srv;
    ID3D11BlendState* opaque;
    int client_w, client_h;
    ID3D11VertexShader* vs;
    ID3D11PixelShader* ps;
    ID3D11InputLayout* layout;
    ID3D11Buffer* vertices;
    ID3D11Buffer* constants;
    ID3D11BlendState* blend;
    ID3D11SamplerState* sampler;
    ID3D11SamplerState* linear;
    ID3D11RasterizerState* raster;
    ID3D11ShaderResourceView* white;
    ID3D11ShaderResourceView* images[MAG_IMAGE_LIMIT];
    const void* image_pixels[MAG_IMAGE_LIMIT];
    bool image_smooth[MAG_IMAGE_LIMIT];
    MagGpuText texts[MAG_GPU_TEXTS]; // linear, image_smooth: boyali cizim (25.7)
    double render_us;
} mag_gpu;
static MagGpuVertex mag_gpu_vertices[MAG_GPU_VERTICES];
static const char* MagGpuError(void) {
    return mag_gpu.error;
}
static bool MagGpuActive(void) {
    return mag_gpu.active;
}
#define MAG_GPU_RELEASE(p) \
    do { \
        if (p) { \
            IUnknown_Release((IUnknown*)(p)); \
            (p) = NULL; \
        } \
    } while (0)
static void MagAtlasRelease(void);
static void MagGpuReleaseAll(void) {
    MagAtlasRelease();
    for (int i = 0; i < MAG_IMAGE_LIMIT; ++i) {
        MAG_GPU_RELEASE(mag_gpu.images[i]);
        mag_gpu.image_pixels[i] = NULL;
    }
    for (int i = 0; i < MAG_GPU_TEXTS; ++i) {
        MAG_GPU_RELEASE(mag_gpu.texts[i].view);
        MAG_GPU_RELEASE(mag_gpu.texts[i].texture);
        mag_gpu.texts[i].key = 0;
    }
    MAG_GPU_RELEASE(mag_gpu.white);
    MAG_GPU_RELEASE(mag_gpu.raster);
    MAG_GPU_RELEASE(mag_gpu.sampler);
    MAG_GPU_RELEASE(mag_gpu.linear);
    MAG_GPU_RELEASE(mag_gpu.blend);
    MAG_GPU_RELEASE(mag_gpu.constants);
    MAG_GPU_RELEASE(mag_gpu.vertices);
    MAG_GPU_RELEASE(mag_gpu.layout);
    MAG_GPU_RELEASE(mag_gpu.ps);
    MAG_GPU_RELEASE(mag_gpu.vs);
    MAG_GPU_RELEASE(mag_gpu.opaque);
    MAG_GPU_RELEASE(mag_gpu.post_cb);
    MAG_GPU_RELEASE(mag_gpu.relief_srv);
    MAG_GPU_RELEASE(mag_gpu.relief);
    MAG_GPU_RELEASE(mag_gpu.shade_srv);
    MAG_GPU_RELEASE(mag_gpu.shade);
    MAG_GPU_RELEASE(mag_gpu.post_ps);
    MAG_GPU_RELEASE(mag_gpu.vision_ps);
    MAG_GPU_RELEASE(mag_gpu.area_ps);
    MAG_GPU_RELEASE(mag_gpu.back_rtv);
    MAG_GPU_RELEASE(mag_gpu.scene_srv);
    MAG_GPU_RELEASE(mag_gpu.scene_rtv);
    MAG_GPU_RELEASE(mag_gpu.scene);
    MAG_GPU_RELEASE(mag_gpu.target_srv);
    MAG_GPU_RELEASE(mag_gpu.staging);
    MAG_GPU_RELEASE(mag_gpu.rtv);
    MAG_GPU_RELEASE(mag_gpu.target);
    MAG_GPU_RELEASE(mag_gpu.swap);
    if (mag_gpu.context) ID3D11DeviceContext_ClearState(mag_gpu.context);
    MAG_GPU_RELEASE(mag_gpu.context);
    MAG_GPU_RELEASE(mag_gpu.device);
    mag_gpu.active = false;
}
static void MagGpuShutdown(void) {
    MagGpuReleaseAll();
}
static bool MagGpuFail(const char* text, HRESULT hr) {
    sprintf_s(mag_gpu.error, sizeof(mag_gpu.error), "%s (0x%08lX)", text, (unsigned long)hr);
    MagGpuReleaseAll();
    return false;
}
static const char mag_gpu_hlsl[] =
    "cbuffer C:register(b0){float2 size;float2 pad;};"
    "struct VI{float2 p:POSITION;float2 t:TEXCOORD;float4 c:COLOR;float o:OPACITY;};"
    "struct VO{float4 p:SV_POSITION;float2 t:TEXCOORD;float4 c:COLOR;float o:OPACITY;};"
    "VO vs(VI i){VO o;o.p=float4(i.p.x/size.x*2-1,1-i.p.y/size.y*2,0,1);o.t=i.t;o.c=i.c;o.o=i.o;return o;}"
    "Texture2D tex:register(t0);SamplerState smp:register(s0);float4 ps(VO i):SV_TARGET{return tex.Sample(smp,i.t)*i.c*float4(1,1,1,i.o);}"
    // Kucultme: hedef pikselin kaynaktaki kutusunun alfa agirlikli ortalamasi; renk yerinde kaynagin doku icindeki
    // dikdortgeni tasinir (komsu kareye tasmaz).
    "float4 area(VO i):SV_TARGET{float2 z;tex.GetDimensions(z.x,z.y);float2 t=i.t*z;"
    "float2 f=float2(length(float2(ddx(t.x),ddy(t.x))),length(float2(ddx(t.y),ddy(t.y))));float2 a=t-f*0.5,b=t+f*0.5;"
    "int2 p=(int2)floor(a),q=(int2)ceil(b),s=max((q-p+15)/16,1),lo=(int2)(i.c.xy+0.5),hi=(int2)(i.c.zw+0.5)-1;float4 m=0;float n=0;"
    "[loop]for(int y=p.y;y<q.y;y+=s.y){[loop]for(int x=p.x;x<q.x;x+=s.x){float2 w=min(b,float2(x+s.x,y+s.y))-max(a,float2(x,y));"
    "if(w.x>0&&w.y>0){float4 v=tex.Load(int3(clamp(int2(x,y),lo,hi),0));float k=w.x*w.y;m+=float4(v.rgb*v.a,v.a)*k;n+=k;}}}"
    "if(m.a<=0.002)discard;return float4(m.rgb/m.a,m.a/n*i.o);}"
    // Son islem (22.4a): a = piksel, karisim, vinyet, gren; b = tohum (bitler), LUT S, genislik, yukseklik;
    // c = karanlik, isik sayisi (22.5a); lp = isiklar (x, y, yaricap; renk 0..1).
    "cbuffer P:register(b1){float4 la;float4 lb;float4 lc;float4 lp[128];};Texture2D lut:register(t1);Texture2D<float> shd:register(t2);Texture2D rlf:register(t3);"
    // Isigin duvarda bitisi (Eksikler 18): look.c MagShadeAt ile ayni hesap.
    "float shade(int k,float soft,float dx,float dy,float dist){float p=dx/(abs(dx)+abs(dy)+1e-6);float a=(dy>=0?1.0-p:3.0+p)*64.0;int i=(int)a;"
    "float f=a-(float)i,d0=shd.Load(int3(i&255,k,0)),d1=shd.Load(int3((i+1)&255,k,0));if(d0<d1*1.3&&d1<d0*1.3)d0=d1=d0*d1/(d1*(1.0-f)+d0*f);"
    "float s0=saturate((d0-dist)/soft+1.0),s1=saturate((d1-dist)/soft+1.0);return s0+(s1-s0)*f;}"
    "uint hsh(uint x,uint y,uint s){uint h=x*0x8DA6B343u^y*0xD8163841u^s*0xCB1AB31Fu;h^=h>>13;h*=0x5BD1E995u;h^=h>>15;return h;}"
    "float3 lt(int r,int g,int b,int S){return lut.Load(int3(b*S+r,g,0)).rgb*255;}"
    "float4 post(VO i):SV_TARGET{int x=(int)i.p.x,y=(int)i.p.y,N=max((int)la.x,1),W=(int)lb.z,H=(int)lb.w,sx=x,sy=y;"
    "if(N>1){sx=min(x/N*N+N/2,W-1);sy=min(y/N*N+N/2,H-1);}float3 c=tex.Load(int3(sx,sy,0)).rgb*255;int S=(int)lb.y;"
    "if(S>1&&la.y>0){float3 f=c*(float)(S-1)/255.0;int3 l0=(int3)f;int3 l1=min(l0+1,S-1);float3 t=f-(float3)l0;"
    "float3 c00=lerp(lt(l0.x,l0.y,l0.z,S),lt(l1.x,l0.y,l0.z,S),t.x);float3 c10=lerp(lt(l0.x,l1.y,l0.z,S),lt(l1.x,l1.y,l0.z,S),t.x);"
    "float3 c01=lerp(lt(l0.x,l0.y,l1.z,S),lt(l1.x,l0.y,l1.z,S),t.x);float3 c11=lerp(lt(l0.x,l1.y,l1.z,S),lt(l1.x,l1.y,l1.z,S),t.x);"
    "float3 g=lerp(lerp(c00,c10,t.y),lerp(c01,c11,t.y),t.z);c=c+(g-c)*la.y;}"
    "if(lc.x>0){float qx=(float)sx+0.5,qy=(float)sy+0.5;float3 L=1.0-lc.x;int n=(int)lc.y;float4 M=0;if(lc.z>0){M=rlf.Load(int3(sx,sy,0));M.rgb=M.rgb*2.0-1.0;}[loop]for(int k=0;k<n;k++){float4 P=lp[k*2];float4 Q=lp[k*2+1];"
    "float dx=qx-P.x,dy=qy-P.y;if(abs(dx)>=P.z||abs(dy)>=P.z)continue;float d2=dx*dx+dy*dy;if(d2>=P.z*P.z)continue;float dist=sqrt(d2),t=1.0-dist/P.z,f=t*t*lc.x;if(Q.w>0)f*=shade(k,Q.w,dx,dy,dist);"
    "if(M.a>0)f*=clamp(M.b-(M.r*dx-M.g*dy)/(0.3*P.z),0.0,1.8);L+=f*Q.rgb;}c*=min(L,1.0);}"
    "if(la.z>0){float dx=((float)x+0.5)/(float)W*2.0-1.0,dy=((float)y+0.5)/(float)H*2.0-1.0,d=(dx*dx+dy*dy)*0.5;c*=1.0-la.z*d;}"
    "if(la.w>0){c+=(float)((int)(hsh((uint)(x/N),(uint)(y/N),asuint(lb.x))>>24)-128)*la.w*0.25;}"
    "return float4(saturate(c/255.0),1);}"
    // Renk korlugu ve karsitlik (vision.c): la, lb, lc = donusumun uc satiri.
    "float4 vision(VO i):SV_TARGET{float4 c=float4(tex.Load(int3((int)i.p.x,(int)i.p.y,0)).rgb*255.0,1);"
    "return float4(saturate(float3(dot(la,c),dot(lb,c),dot(lc,c))/255.0),1);}";
static ID3D11ShaderResourceView* MagGpuTexture(int w, int h, const void* pixels, int pitch, ID3D11Texture2D** keep) {
    D3D11_TEXTURE2D_DESC d = {0};
    d.Width = (UINT)w;
    d.Height = (UINT)h;
    d.MipLevels = 1;
    d.ArraySize = 1;
    d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    d.SampleDesc.Count = 1;
    d.Usage = D3D11_USAGE_IMMUTABLE;
    d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA s = {pixels, (UINT)pitch, 0};
    ID3D11Texture2D* t = NULL;
    ID3D11ShaderResourceView* v = NULL;
    if (FAILED(ID3D11Device_CreateTexture2D(mag_gpu.device, &d, &s, &t))) return NULL;
    if (FAILED(ID3D11Device_CreateShaderResourceView(mag_gpu.device, (ID3D11Resource*)t, NULL, &v))) {
        ID3D11Texture2D_Release(t);
        return NULL;
    }
    if (keep)
        *keep = t;
    else
        ID3D11Texture2D_Release(t);
    return v;
}
// Takas zincirinin arka tamponu (pencere boyutu).
static HRESULT MagGpuBackBuffer(void) {
    ID3D11Texture2D* back = NULL;
    HRESULT hr = IDXGISwapChain_GetBuffer(mag_gpu.swap, 0, &IID_ID3D11Texture2D, (void**)&back);
    if (FAILED(hr)) return hr;
    hr = ID3D11Device_CreateRenderTargetView(mag_gpu.device, (ID3D11Resource*)back, NULL, &mag_gpu.back_rtv);
    ID3D11Texture2D_Release(back);
    return hr;
}
// Cihaz ve boru hatti. window NULL: ekransiz hedef + geri okuma. warp: yazilimsal D3D (testler ve donanim yoksa).
static bool MagGpuInit(HWND window, int width, int height, bool warp) {
    MagGpuReleaseAll();
    mag_gpu.error[0] = 0;
    mag_gpu.window = window;
    mag_gpu.windowed = window != NULL;
    mag_gpu.width = width;
    mag_gpu.height = height;
    mag_gpu.warp = warp;
    if (mag_gpu.no_device_test) return MagGpuFail("D3D11 DEVICE UNAVAILABLE (TEST)", E_FAIL);
    RECT client = {0, 0, width, height};
    if (window) GetClientRect(window, &client);
    mag_gpu.client_w = client.right > 0 ? client.right : 1;
    mag_gpu.client_h = client.bottom > 0 ? client.bottom : 1;
    D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0};
    HRESULT hr = E_FAIL;
    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    for (int attempt = warp ? 1 : 0; attempt < 2 && FAILED(hr); ++attempt) {
        D3D_DRIVER_TYPE type = attempt ? D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE;
        if (window) {
            DXGI_SWAP_CHAIN_DESC sc = {0};
            sc.BufferDesc.Width = (UINT)mag_gpu.client_w;
            sc.BufferDesc.Height = (UINT)mag_gpu.client_h;
            sc.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
            sc.SampleDesc.Count = 1;
            sc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            sc.BufferCount = 1;
            sc.OutputWindow = window;
            sc.Windowed = TRUE;
            sc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
            hr = D3D11CreateDeviceAndSwapChain(NULL, type, NULL, flags, levels, 3, D3D11_SDK_VERSION, &sc, &mag_gpu.swap,
                                               &mag_gpu.device, NULL, &mag_gpu.context);
        } else
            hr =
                D3D11CreateDevice(NULL, type, NULL, flags, levels, 3, D3D11_SDK_VERSION, &mag_gpu.device, NULL, &mag_gpu.context);
        if (SUCCEEDED(hr)) mag_gpu.warp = attempt != 0;
    }
    if (FAILED(hr)) return MagGpuFail("D3D11 DEVICE CREATION FAILED", hr);
    {
        D3D11_TEXTURE2D_DESC d = {0};
        d.Width = (UINT)width;
        d.Height = (UINT)height;
        d.MipLevels = 1;
        d.ArraySize = 1;
        d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        d.SampleDesc.Count = 1;
        d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        hr = ID3D11Device_CreateTexture2D(mag_gpu.device, &d, NULL, &mag_gpu.target);
        if (SUCCEEDED(hr))
            hr = ID3D11Device_CreateTexture2D(mag_gpu.device, &d, NULL, &mag_gpu.scene); // hedef ve ara sahne (gorunum)
        if (SUCCEEDED(hr)) {
            d.BindFlags = 0;
            d.Usage = D3D11_USAGE_STAGING;
            d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
            hr = ID3D11Device_CreateTexture2D(mag_gpu.device, &d, NULL, &mag_gpu.staging);
        }
    }
    if (FAILED(hr) ||
        FAILED(hr = ID3D11Device_CreateRenderTargetView(mag_gpu.device, (ID3D11Resource*)mag_gpu.target, NULL, &mag_gpu.rtv)) ||
        FAILED(
            hr = ID3D11Device_CreateRenderTargetView(mag_gpu.device, (ID3D11Resource*)mag_gpu.scene, NULL, &mag_gpu.scene_rtv)) ||
        FAILED(hr = ID3D11Device_CreateShaderResourceView(mag_gpu.device, (ID3D11Resource*)mag_gpu.target, NULL,
                                                          &mag_gpu.target_srv)) ||
        FAILED(hr = ID3D11Device_CreateShaderResourceView(mag_gpu.device, (ID3D11Resource*)mag_gpu.scene, NULL,
                                                          &mag_gpu.scene_srv)) ||
        (window && FAILED(hr = MagGpuBackBuffer())))
        return MagGpuFail("D3D11 RENDER TARGET FAILED", hr);
    ID3DBlob* code = NULL;
    ID3DBlob* errors = NULL;
    hr = D3DCompile(mag_gpu_hlsl, sizeof(mag_gpu_hlsl) - 1, "mag", NULL, NULL, "vs", "vs_4_0", 0, 0, &code, &errors);
    if (errors) ID3D10Blob_Release(errors);
    if (FAILED(hr)) return MagGpuFail("D3D11 VERTEX SHADER COMPILE FAILED", hr);
    D3D11_INPUT_ELEMENT_DESC input[] = {{"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
                                        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0},
                                        {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0},
                                        {"OPACITY", 0, DXGI_FORMAT_R32_FLOAT, 0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0}};
    hr = ID3D11Device_CreateVertexShader(mag_gpu.device, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL,
                                         &mag_gpu.vs);
    if (SUCCEEDED(hr))
        hr = ID3D11Device_CreateInputLayout(mag_gpu.device, input, 4, ID3D10Blob_GetBufferPointer(code),
                                            ID3D10Blob_GetBufferSize(code), &mag_gpu.layout);
    ID3D10Blob_Release(code);
    if (FAILED(hr)) return MagGpuFail("D3D11 VERTEX STAGE FAILED", hr);
    hr = D3DCompile(mag_gpu_hlsl, sizeof(mag_gpu_hlsl) - 1, "mag", NULL, NULL, "ps", "ps_4_0", 0, 0, &code, &errors);
    if (errors) ID3D10Blob_Release(errors);
    if (FAILED(hr)) return MagGpuFail("D3D11 PIXEL SHADER COMPILE FAILED", hr);
    hr = ID3D11Device_CreatePixelShader(mag_gpu.device, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL,
                                        &mag_gpu.ps);
    ID3D10Blob_Release(code);
    if (FAILED(hr)) return MagGpuFail("D3D11 PIXEL STAGE FAILED", hr);
    hr = D3DCompile(mag_gpu_hlsl, sizeof(mag_gpu_hlsl) - 1, "mag", NULL, NULL, "post", "ps_4_0", 0, 0, &code, &errors);
    if (errors) ID3D10Blob_Release(errors);
    if (FAILED(hr)) return MagGpuFail("D3D11 LOOK SHADER COMPILE FAILED", hr);
    hr = ID3D11Device_CreatePixelShader(mag_gpu.device, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL,
                                        &mag_gpu.post_ps);
    ID3D10Blob_Release(code);
    if (FAILED(hr)) return MagGpuFail("D3D11 LOOK STAGE FAILED", hr);
    hr = D3DCompile(mag_gpu_hlsl, sizeof(mag_gpu_hlsl) - 1, "mag", NULL, NULL, "vision", "ps_4_0", 0, 0, &code, &errors);
    if (errors) ID3D10Blob_Release(errors);
    if (FAILED(hr)) return MagGpuFail("D3D11 VISION SHADER COMPILE FAILED", hr);
    hr = ID3D11Device_CreatePixelShader(mag_gpu.device, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL,
                                        &mag_gpu.vision_ps);
    ID3D10Blob_Release(code);
    if (FAILED(hr)) return MagGpuFail("D3D11 VISION STAGE FAILED", hr);
    hr = D3DCompile(mag_gpu_hlsl, sizeof(mag_gpu_hlsl) - 1, "mag", NULL, NULL, "area", "ps_4_0", 0, 0, &code, &errors);
    if (errors) ID3D10Blob_Release(errors);
    if (FAILED(hr)) return MagGpuFail("D3D11 AREA SHADER COMPILE FAILED", hr);
    hr = ID3D11Device_CreatePixelShader(mag_gpu.device, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL,
                                        &mag_gpu.area_ps);
    ID3D10Blob_Release(code);
    if (FAILED(hr)) return MagGpuFail("D3D11 AREA STAGE FAILED", hr);
    D3D11_BUFFER_DESC b = {0};
    b.ByteWidth = (UINT)sizeof(mag_gpu_vertices);
    b.Usage = D3D11_USAGE_DYNAMIC;
    b.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    b.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(hr = ID3D11Device_CreateBuffer(mag_gpu.device, &b, NULL, &mag_gpu.vertices)))
        return MagGpuFail("D3D11 VERTEX BUFFER FAILED", hr);
    f32 size[4] = {(f32)width, (f32)height, 0, 0};
    D3D11_BUFFER_DESC cb = {0};
    cb.ByteWidth = 16;
    cb.Usage = D3D11_USAGE_IMMUTABLE;
    cb.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    D3D11_SUBRESOURCE_DATA cs = {size, 0, 0};
    if (FAILED(hr = ID3D11Device_CreateBuffer(mag_gpu.device, &cb, &cs, &mag_gpu.constants)))
        return MagGpuFail("D3D11 CONSTANT BUFFER FAILED", hr);
    D3D11_BUFFER_DESC pb = {0};
    pb.ByteWidth = (UINT)(sizeof(f32) * (12 + 8 * MAG_LIGHTS));
    pb.Usage = D3D11_USAGE_DYNAMIC;
    pb.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    pb.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(hr = ID3D11Device_CreateBuffer(mag_gpu.device, &pb, NULL, &mag_gpu.post_cb)))
        return MagGpuFail("D3D11 LOOK BUFFER FAILED", hr);
    D3D11_TEXTURE2D_DESC td = {0};
    td.Width = MAG_SHADE_RAYS, td.Height = MAG_LIGHTS, td.MipLevels = td.ArraySize = 1, td.SampleDesc.Count = 1;
    td.Format = DXGI_FORMAT_R32_FLOAT;
    td.Usage = D3D11_USAGE_DYNAMIC;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    td.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(hr = ID3D11Device_CreateTexture2D(mag_gpu.device, &td, NULL, &mag_gpu.shade)) ||
        FAILED(
            hr = ID3D11Device_CreateShaderResourceView(mag_gpu.device, (ID3D11Resource*)mag_gpu.shade, NULL, &mag_gpu.shade_srv)))
        return MagGpuFail("D3D11 LIGHT TEXTURE FAILED", hr);
    D3D11_BLEND_DESC bl = {0};
    bl.RenderTarget[0].BlendEnable = TRUE;
    bl.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    bl.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    bl.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bl.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO;
    bl.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    bl.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bl.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    if (FAILED(hr = ID3D11Device_CreateBlendState(mag_gpu.device, &bl, &mag_gpu.blend)))
        return MagGpuFail("D3D11 BLEND STATE FAILED", hr);
    D3D11_BLEND_DESC op = {0};
    op.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL; // pencereye aktarma: karisimsiz
    if (FAILED(hr = ID3D11Device_CreateBlendState(mag_gpu.device, &op, &mag_gpu.opaque)))
        return MagGpuFail("D3D11 BLEND STATE FAILED", hr);
    D3D11_SAMPLER_DESC sd = {0};
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    if (FAILED(hr = ID3D11Device_CreateSamplerState(mag_gpu.device, &sd, &mag_gpu.sampler)))
        return MagGpuFail("D3D11 SAMPLER FAILED", hr);
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR; // boyali cizim: mipmap'li yumusak ornekleme (25.7)
    if (FAILED(hr = ID3D11Device_CreateSamplerState(mag_gpu.device, &sd, &mag_gpu.linear)))
        return MagGpuFail("D3D11 SAMPLER FAILED", hr);
    D3D11_RASTERIZER_DESC rd = {0};
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthClipEnable = TRUE;
    rd.ScissorEnable = TRUE; // ayna kirpmasi (MAG_FRAME_CLIP); olagan dikdortgen butun hedef
    if (FAILED(hr = ID3D11Device_CreateRasterizerState(mag_gpu.device, &rd, &mag_gpu.raster)))
        return MagGpuFail("D3D11 RASTERIZER FAILED", hr);
    u32 white = 0xFFFFFFFF;
    mag_gpu.white = MagGpuTexture(1, 1, &white, 4, NULL);
    if (!mag_gpu.white) return MagGpuFail("D3D11 TEXTURE FAILED", E_FAIL);
    mag_gpu.active = true;
    return true;
}
// Boyali cizim (25.7): mipmap zinciri islemcide; saydam piksellerin rengi komsu opak renklerden (dogrusal ornekleme kenarda
// koyu hale yapmaz), her seviye bir ustunun 2 x 2 alfa agirlikli ortalamasi.
static ID3D11ShaderResourceView* MagGpuSmoothTexture(const MagImage* im) {
    int levels = 1;
    for (int w = im->width, h = im->height; w > 1 || h > 1; w = w > 1 ? w / 2 : 1, h = h > 1 ? h / 2 : 1) ++levels;
    if (levels > 16) levels = 16;
    size_t total = 0;
    for (int l = 0, w = im->width, h = im->height; l < levels; ++l, w = w > 1 ? w / 2 : 1, h = h > 1 ? h / 2 : 1)
        total += (size_t)w * h;
    u32* chain = malloc(total * 4);
    if (!chain) return NULL;
    D3D11_SUBRESOURCE_DATA data[16];
    u32* level = chain;
    int w = im->width, h = im->height;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            u32 c = im->pixels[y * w + x];
            if (c >> 24) {
                level[y * w + x] = c;
                continue;
            }
            u32 r = 0, g = 0, b = 0, n = 0;
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx) {
                    int xx = x + dx, yy = y + dy;
                    if (xx < 0 || yy < 0 || xx >= w || yy >= h) continue;
                    u32 o = im->pixels[yy * w + xx];
                    if (!(o >> 24)) continue;
                    r += (o >> 16) & 255;
                    g += (o >> 8) & 255;
                    b += o & 255;
                    ++n;
                }
            level[y * w + x] = n ? (r / n) << 16 | (g / n) << 8 | (b / n) : 0;
        }
    for (int l = 0; l < levels; ++l) {
        data[l].pSysMem = level;
        data[l].SysMemPitch = (UINT)w * 4;
        data[l].SysMemSlicePitch = 0;
        if (l + 1 == levels) break;
        int nw = w > 1 ? w / 2 : 1, nh = h > 1 ? h / 2 : 1;
        u32* next = level + (size_t)w * h;
        for (int y = 0; y < nh; ++y)
            for (int x = 0; x < nw; ++x) {
                f32 a = 0, r = 0, g = 0, b = 0, cr = 0, cg = 0, cb = 0;
                int n = 0;
                for (int k = 0; k < 4; ++k) {
                    int xx = x * 2 + (k & 1), yy = y * 2 + (k >> 1);
                    if (xx >= w) xx = w - 1;
                    if (yy >= h) yy = h - 1;
                    u32 c = level[yy * w + xx];
                    f32 al = (f32)(c >> 24);
                    a += al;
                    r += (f32)((c >> 16) & 255) * al;
                    g += (f32)((c >> 8) & 255) * al;
                    b += (f32)(c & 255) * al;
                    cr += (f32)((c >> 16) & 255);
                    cg += (f32)((c >> 8) & 255);
                    cb += (f32)(c & 255);
                    ++n;
                }
                next[y * nw + x] =
                    a > 0 ? (u32)(a / 4 + 0.5f) << 24 | (u32)(r / a + 0.5f) << 16 | (u32)(g / a + 0.5f) << 8 | (u32)(b / a + 0.5f)
                          : (u32)(cr / n + 0.5f) << 16 | (u32)(cg / n + 0.5f) << 8 | (u32)(cb / n + 0.5f);
            }
        level = next;
        w = nw;
        h = nh;
    }
    D3D11_TEXTURE2D_DESC d = {0};
    d.Width = (UINT)im->width;
    d.Height = (UINT)im->height;
    d.MipLevels = (UINT)levels;
    d.ArraySize = 1;
    d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    d.SampleDesc.Count = 1;
    d.Usage = D3D11_USAGE_IMMUTABLE;
    d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    ID3D11Texture2D* t = NULL;
    ID3D11ShaderResourceView* v = NULL;
    if (SUCCEEDED(ID3D11Device_CreateTexture2D(mag_gpu.device, &d, data, &t))) {
        if (FAILED(ID3D11Device_CreateShaderResourceView(mag_gpu.device, (ID3D11Resource*)t, NULL, &v))) v = NULL;
        ID3D11Texture2D_Release(t);
    }
    free(chain);
    return v;
}
// Doku atlasi (27.4): keskin (piksel) gorseller 2048x2048 sayfalara raf yontemiyle dizilir; ardisik cizimler ayni sayfayi
// kullaninca tek cagrida birlesir (eskiden her farkli gorsel ayri cagriydi). 512 pikselden buyuk gorsel ve boyali
// (yumusak, mip zincirli) gorsel kendi dokusunda kalir. Gorselin pikselleri degisince (yeniden yukleme) yeni yere yazilir;
// sayfalar dolunca o kare kendi dokulariyla cizilir ve sonraki karenin basinda atlas bastan kurulur (kare ortasinda
// birakilan doku kullanilmaz). Yazilim cizicisi atlas bilmez; iki cizici ayni kareyi uretir.
enum { MAG_ATLAS_SIZE = 2048, MAG_ATLAS_PAGES = 16, MAG_ATLAS_IMAGE = 512 };
static struct {
    ID3D11Texture2D* texture[MAG_ATLAS_PAGES];
    ID3D11ShaderResourceView* view[MAG_ATLAS_PAGES];
    int pages, x, y, row, resets, limit; // limit: sayfa siniri (0: MAG_ATLAS_PAGES; testler kucultur)
    bool full;
    short page[MAG_IMAGE_LIMIT], ax[MAG_IMAGE_LIMIT], ay[MAG_IMAGE_LIMIT];
    const void* pixels[MAG_IMAGE_LIMIT];
} mag_atlas;
static void MagAtlasRelease(void) {
    for (int i = 0; i < MAG_ATLAS_PAGES; ++i) {
        MAG_GPU_RELEASE(mag_atlas.view[i]);
        MAG_GPU_RELEASE(mag_atlas.texture[i]);
    }
    for (int i = 0; i < MAG_IMAGE_LIMIT; ++i) mag_atlas.pixels[i] = NULL;
    mag_atlas.pages = mag_atlas.x = mag_atlas.y = mag_atlas.row = 0;
    mag_atlas.full = false;
}
static bool MagAtlasPage(void) {
    if (mag_atlas.pages >= (mag_atlas.limit ? mag_atlas.limit : MAG_ATLAS_PAGES)) return false;
    u32* zero = calloc((size_t)MAG_ATLAS_SIZE * MAG_ATLAS_SIZE, 4); // sayfa bos (saydam) baslar; yalniz kurulurken gerekir
    if (!zero) return false;
    D3D11_TEXTURE2D_DESC d = {0};
    d.Width = d.Height = MAG_ATLAS_SIZE;
    d.MipLevels = d.ArraySize = 1;
    d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    d.SampleDesc.Count = 1;
    d.Usage = D3D11_USAGE_DEFAULT;
    d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA s = {zero, MAG_ATLAS_SIZE * 4, 0};
    int k = mag_atlas.pages;
    HRESULT made = ID3D11Device_CreateTexture2D(mag_gpu.device, &d, &s, &mag_atlas.texture[k]);
    free(zero);
    if (FAILED(made)) return false;
    if (FAILED(ID3D11Device_CreateShaderResourceView(mag_gpu.device, (ID3D11Resource*)mag_atlas.texture[k], NULL,
                                                     &mag_atlas.view[k]))) {
        MAG_GPU_RELEASE(mag_atlas.texture[k]);
        return false;
    }
    ++mag_atlas.pages;
    mag_atlas.x = mag_atlas.y = mag_atlas.row = 0;
    return true;
}
// Gorselin kaynagi: atlas sayfasi ya da kendi dokusu. uv = {kaynak x kaymasi, y kaymasi, doku genisligi, yuksekligi}.
static ID3D11ShaderResourceView* MagGpuImage(int image);
static ID3D11ShaderResourceView* MagGpuSource(int image, const MagImage* im, bool smooth, f32 uv[4]) {
    uv[0] = uv[1] = 0;
    uv[2] = (f32)im->width;
    uv[3] = (f32)im->height;
    if (smooth || image < 0 || image >= MAG_IMAGE_LIMIT || im->width > MAG_ATLAS_IMAGE || im->height > MAG_ATLAS_IMAGE)
        return MagGpuImage(image);
    if (mag_atlas.pixels[image] != im->pixels) {
        if (mag_atlas.full) return MagGpuImage(image);
        if (mag_atlas.pages == 0 || mag_atlas.x + im->width + 1 > MAG_ATLAS_SIZE) {
            mag_atlas.x = 0;
            mag_atlas.y += mag_atlas.row;
            mag_atlas.row = 0;
        }
        if (mag_atlas.pages == 0 || mag_atlas.y + im->height + 1 > MAG_ATLAS_SIZE) {
            if (!MagAtlasPage()) {
                mag_atlas.full = true;
                return MagGpuImage(image);
            }
        }
        D3D11_BOX box = {
            (UINT)mag_atlas.x, (UINT)mag_atlas.y, 0, (UINT)(mag_atlas.x + im->width), (UINT)(mag_atlas.y + im->height), 1};
        ID3D11DeviceContext_UpdateSubresource(mag_gpu.context, (ID3D11Resource*)mag_atlas.texture[mag_atlas.pages - 1], 0, &box,
                                              im->pixels, (UINT)im->width * 4, 0);
        mag_atlas.page[image] = (short)(mag_atlas.pages - 1);
        mag_atlas.ax[image] = (short)mag_atlas.x;
        mag_atlas.ay[image] = (short)mag_atlas.y;
        mag_atlas.pixels[image] = im->pixels;
        mag_atlas.x += im->width + 1; // 1 piksel saydam aralik
        if (im->height + 1 > mag_atlas.row) mag_atlas.row = im->height + 1;
    }
    uv[0] = mag_atlas.ax[image];
    uv[1] = mag_atlas.ay[image];
    uv[2] = uv[3] = MAG_ATLAS_SIZE;
    return mag_atlas.view[mag_atlas.page[image]];
}
static ID3D11ShaderResourceView* MagGpuImage(int image) {
    const MagImage* im = MagImageAt(image);
    if (!im || image < 0 || image >= MAG_IMAGE_LIMIT) return NULL;
    bool smooth = mag_art_smooth != 0;
    if (mag_gpu.images[image] && mag_gpu.image_pixels[image] == im->pixels && mag_gpu.image_smooth[image] == smooth)
        return mag_gpu.images[image];
    MAG_GPU_RELEASE(mag_gpu.images[image]);
    mag_gpu.images[image] =
        smooth ? MagGpuSmoothTexture(im) : MagGpuTexture(im->width, im->height, im->pixels, im->width * 4, NULL);
    mag_gpu.image_pixels[image] = im->pixels;
    mag_gpu.image_smooth[image] = smooth;
    return mag_gpu.images[image];
}
// Metin: maske motorun glif cizimiyle (ayni yerlesim), dokusu onbellekte (font, olcek, metin; renk kose rengidir).
static ID3D11ShaderResourceView* MagGpuTextView(const MagFrameCommand* c, int* x, int* y, int* w, int* h) {
    const char* text = mag_frame.text + c->text;
    int font = c->font < mag_font_count && (c->font == 0 || mag_fonts[c->font].ok) ? c->font : 0;
    f32 scale = c->w;
    uint64_t key = UINT64_C(1469598103934665603);
    for (const char* p = text; *p; ++p) {
        key ^= (unsigned char)*p;
        key *= UINT64_C(1099511628211);
    }
    key ^= (uint64_t)font * 0x9E3779B1u;
    u32 sb;
    memcpy(&sb, &scale, 4);
    key ^= (uint64_t)sb << 20;
    if (!key) key = 1;
    int lines = 1;
    for (const char* p = text; *p; ++p) lines += *p == '\n';
    int ox = (int)floorf(c->x) - 8, oy = (int)floorf(c->y) - 8, mw = (int)ceilf((f32)TextMeasure(font, text) * scale) + 32,
        mh = (int)ceilf((f32)lines * (f32)MagFontLine(font) * scale) + 32;
    for (int i = 0; i < MAG_GPU_TEXTS; ++i)
        if (mag_gpu.texts[i].key == key && mag_gpu.texts[i].font == font && mag_gpu.texts[i].scale == scale &&
            mag_gpu.texts[i].w == mw && mag_gpu.texts[i].h == mh) {
            // Ayni metin baska yerde: maske konumdan bagimsiz (tam sayi kayma) ise yeniden kullan.
            if (c->x - floorf(c->x) == 0 && c->y - floorf(c->y) == 0) {
                mag_gpu.texts[i].used = mag_gpu.frames;
                *x = ox;
                *y = oy;
                *w = mw;
                *h = mh;
                return mag_gpu.texts[i].view;
            }
        }
    static unsigned char mask[4096 * 1024];
    static u32 pixels[4096 * 1024];
    if ((size_t)mw * (size_t)mh > sizeof(mask) || mw <= 0 || mh <= 0) return NULL;
    memset(mask, 0, (size_t)mw * mh);
    mag_text_mask.data = mask;
    mag_text_mask.x = ox;
    mag_text_mask.y = oy;
    mag_text_mask.w = mw;
    mag_text_mask.h = mh;
    MagFontTextRaw(font, c->x, c->y, 0xFFFFFF, text, scale);
    mag_text_mask.data = NULL;
    for (int i = 0; i < mw * mh; ++i) pixels[i] = ((u32)mask[i] << 24) | 0xFFFFFFu;
    int slot = 0;
    for (int i = 1; i < MAG_GPU_TEXTS; ++i)
        if (mag_gpu.texts[i].used < mag_gpu.texts[slot].used) slot = i;
    MagGpuText* t = &mag_gpu.texts[slot];
    MAG_GPU_RELEASE(t->view);
    MAG_GPU_RELEASE(t->texture);
    t->view = MagGpuTexture(mw, mh, pixels, mw * 4, NULL);
    t->key = key;
    t->font = font;
    t->scale = scale;
    t->w = mw;
    t->h = mh;
    t->used = mag_gpu.frames;
    *x = ox;
    *y = oy;
    *w = mw;
    *h = mh;
    return t->view;
}
static int MagGpuQuad(int n, f32 x0, f32 y0, f32 x1, f32 y1, f32 u0, f32 v0, f32 u1, f32 v1, u32 color, f32 alpha) {
    if (n + 6 > MAG_GPU_VERTICES) return n;
    f32 r = (f32)((color >> 16) & 255) / 255.0f, g = (f32)((color >> 8) & 255) / 255.0f, b = (f32)(color & 255) / 255.0f;
    MagGpuVertex q[4] = {{x0, y0, u0, v0, r, g, b, alpha, 1},
                         {x1, y0, u1, v0, r, g, b, alpha, 1},
                         {x0, y1, u0, v1, r, g, b, alpha, 1},
                         {x1, y1, u1, v1, r, g, b, alpha, 1}};
    mag_gpu_vertices[n] = q[0];
    mag_gpu_vertices[n + 1] = q[1];
    mag_gpu_vertices[n + 2] = q[2];
    mag_gpu_vertices[n + 3] = q[2];
    mag_gpu_vertices[n + 4] = q[1];
    mag_gpu_vertices[n + 5] = q[3];
    return n + 6;
}
static int MagGpuRotated(int n, const MagFrameCommand* c, const f32 uv[4]) {
    if (n + 6 > MAG_GPU_VERTICES) return n;
    f32 radians = c->deg * 0.0174532925f, cs = cosf(radians), sn = sinf(radians);
    MagGpuVertex v[4];
    for (int k = 0; k < 4; ++k) {
        f32 u = ((k & 1) ? (f32)c->width : 0) - c->px, w = ((k & 2) ? (f32)c->height : 0) - c->py;
        f32 su = c->flip ? -u : u;
        v[k].x = c->x + (su * cs - w * sn) * c->w;
        v[k].y = c->y + (su * sn + w * cs) * c->h;
        v[k].u = (uv[0] + (f32)c->sx + ((k & 1) ? (f32)c->width : 0)) / uv[2];
        v[k].v = (uv[1] + (f32)c->sy + ((k & 2) ? (f32)c->height : 0)) / uv[3];
        v[k].r = v[k].g = v[k].b = v[k].a = v[k].o = 1;
    }
    mag_gpu_vertices[n] = v[0];
    mag_gpu_vertices[n + 1] = v[1];
    mag_gpu_vertices[n + 2] = v[2];
    mag_gpu_vertices[n + 3] = v[2];
    mag_gpu_vertices[n + 4] = v[1];
    mag_gpu_vertices[n + 5] = v[3];
    return n + 6;
}
// Yere dusen golge (cast_shadows.c): siyah, resmin alfasi kadar; koyuluk ustten alta degisir.
static int MagGpuShadow(int n, const MagFrameCommand* c, const f32 uv[4]) {
    if (n + 6 > MAG_GPU_VERTICES) return n;
    MagGpuVertex v[4];
    for (int k = 0; k < 4; ++k) {
        const f32 u = (k & 1) ? (f32)c->width : 0, w = (k & 2) ? (f32)c->height : 0;
        v[k].x = c->x + u * c->px + w * c->w;
        v[k].y = c->y + u * c->py + w * c->h;
        v[k].u = (uv[0] + (f32)c->sx + u) / uv[2];
        v[k].v = (uv[1] + (f32)c->sy + w) / uv[3];
        v[k].r = v[k].g = v[k].b = 0;
        v[k].a = (f32)((k & 2) ? c->color & 65535 : c->color >> 16) / 65535.0f;
        v[k].o = 1;
    }
    mag_gpu_vertices[n] = v[0];
    mag_gpu_vertices[n + 1] = v[1];
    mag_gpu_vertices[n + 2] = v[2];
    mag_gpu_vertices[n + 3] = v[2];
    mag_gpu_vertices[n + 4] = v[1];
    mag_gpu_vertices[n + 5] = v[3];
    return n + 6;
}
// Egim tamponunu dokuya yukler (kare basina, yalniz kabartili gorsel varsa).
static bool MagGpuRelief(const u32* px) {
    if (!mag_gpu.relief_srv) {
        D3D11_TEXTURE2D_DESC d = {0};
        d.Width = (UINT)mag_gpu.width, d.Height = (UINT)mag_gpu.height, d.MipLevels = d.ArraySize = 1, d.SampleDesc.Count = 1;
        d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        d.Usage = D3D11_USAGE_DYNAMIC, d.BindFlags = D3D11_BIND_SHADER_RESOURCE, d.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(ID3D11Device_CreateTexture2D(mag_gpu.device, &d, NULL, &mag_gpu.relief)) ||
            FAILED(ID3D11Device_CreateShaderResourceView(mag_gpu.device, (ID3D11Resource*)mag_gpu.relief, NULL,
                                                         &mag_gpu.relief_srv))) {
            MAG_GPU_RELEASE(mag_gpu.relief);
            return false;
        }
    }
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(ID3D11DeviceContext_Map(mag_gpu.context, (ID3D11Resource*)mag_gpu.relief, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
        return false;
    for (int y = 0; y < mag_gpu.height; ++y)
        memcpy((u8*)m.pData + (size_t)y * m.RowPitch, px + (size_t)y * (size_t)mag_gpu.width, (size_t)mag_gpu.width * 4);
    ID3D11DeviceContext_Unmap(mag_gpu.context, (ID3D11Resource*)mag_gpu.relief, 0);
    return true;
}
// Pencere boyutu degistiyse takas zinciri yeniden boyutlanir.
static bool MagGpuResize(int cw, int ch) {
    if (cw < 1) cw = 1;
    if (ch < 1) ch = 1;
    if (cw == mag_gpu.client_w && ch == mag_gpu.client_h && mag_gpu.back_rtv) return true;
    ID3D11DeviceContext_OMSetRenderTargets(mag_gpu.context, 0, NULL, NULL);
    MAG_GPU_RELEASE(mag_gpu.back_rtv);
    if (FAILED(IDXGISwapChain_ResizeBuffers(mag_gpu.swap, 1, (UINT)cw, (UINT)ch, DXGI_FORMAT_UNKNOWN, 0))) return false;
    mag_gpu.client_w = cw;
    mag_gpu.client_h = ch;
    return SUCCEEDED(MagGpuBackBuffer());
}
// Listeyi cizer. Temizleme komutu bekleyen cizimleri bosaltir. Gorunum komutu ara sahneyi hedefe son islemle aktarir.
// Pencerede hedef arka tampona aktarilir. Cihaz kaybinda false (cagiran yeniden kurar).
static bool MagGpuDraw(void) {
    if (!mag_gpu.active) return false;
    ++mag_gpu.frames;
    double begin = MagNowUs();
    if (mag_atlas.full) { // onceki karede sayfalar doldu: atlas bastan (kare ortasinda doku birakilmaz)
        MagAtlasRelease();
        ++mag_atlas.resets;
    }
    int calls = 0;
    ID3D11DeviceContext* x = mag_gpu.context;
    D3D11_VIEWPORT vp = {0, 0, (f32)mag_gpu.width, (f32)mag_gpu.height, 0, 1};
    UINT stride = sizeof(MagGpuVertex), offset = 0;
    f32 blend[4] = {0};
    ID3D11DeviceContext_RSSetViewports(x, 1, &vp);
    ID3D11DeviceContext_RSSetState(x, mag_gpu.raster);
    const D3D11_RECT whole = {0, 0, mag_gpu.width, mag_gpu.height};
    ID3D11DeviceContext_RSSetScissorRects(x, 1, &whole);
    ID3D11DeviceContext_OMSetBlendState(x, mag_gpu.blend, blend, 0xFFFFFFFF);
    ID3D11DeviceContext_IASetInputLayout(x, mag_gpu.layout);
    ID3D11DeviceContext_IASetPrimitiveTopology(x, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_IASetVertexBuffers(x, 0, 1, &mag_gpu.vertices, &stride, &offset);
    ID3D11DeviceContext_VSSetShader(x, mag_gpu.vs, NULL, 0);
    ID3D11DeviceContext_VSSetConstantBuffers(x, 0, 1, &mag_gpu.constants);
    ID3D11DeviceContext_PSSetShader(x, mag_gpu.ps, NULL, 0);
    ID3D11DeviceContext_PSSetSamplers(x, 0, 1, &mag_gpu.sampler);
    // Gecis 1: komutlardan kose dizisi ve islem listesi (ayni dokulu ardisik cizimler birlesir; temizleme ve gorunum ayri islem).
    typedef struct {
        int kind, start, count;
        u32 color;
        ID3D11ShaderResourceView* view;
        const MagFrameCommand* look;
        int filter; // 0 nokta, 1 dogrusal (boyali), 2 alan ortalamasi (kucultulen piksel sanati)
    } MagGpuOp;
    static MagGpuOp ops[MAG_FRAME_LIMIT + 1];
    int n = 0, op_count = 0, present = -1;
    bool look = false;
    f32 W = (f32)mag_gpu.width, H = (f32)mag_gpu.height;
    for (int i = 0; i < mag_frame.count; ++i) {
        const MagFrameCommand* c = &mag_frame.commands[i];
        ID3D11ShaderResourceView* view = mag_gpu.white;
        int before = n;
        bool smooth = mag_art_smooth && (c->kind == MAG_FRAME_IMAGE || c->kind == MAG_FRAME_SHADOW ||
                                         c->kind == MAG_FRAME_IMAGE_X); // boyali: gorseller yumusak (karolar, yazi keskin)
        bool shrink = !smooth && c->area && c->w < 0.999f && c->h < 0.999f;
        int filter = smooth ? 1 : shrink ? 2 : 0;
        f32 source[4] = {0}; // area: kaynak dikdortgeni, doku pikseli
        switch (c->kind) {
        case MAG_FRAME_CLEAR:
            ops[op_count].kind = 1;
            ops[op_count].color = c->color;
            ++op_count;
            continue;
        case MAG_FRAME_CLIP:
            ops[op_count].kind = 3;
            ops[op_count].look = c;
            ++op_count;
            continue;
        case MAG_FRAME_VISION:
        case MAG_FRAME_LOOK:
            n = MagGpuQuad(n, 0, 0, W, H, 0, 0, 1, 1, 0xFFFFFF, 1);
            if (n == before) continue;
            ops[op_count].kind = c->kind == MAG_FRAME_LOOK ? 2 : 4;
            ops[op_count].start = before;
            ops[op_count].count = 6;
            ops[op_count].look = c;
            ++op_count;
            look = look || c->kind == MAG_FRAME_LOOK;
            continue;
        case MAG_FRAME_RECT: {
            if (!isfinite(c->x) || !isfinite(c->y) || !isfinite(c->w) || !isfinite(c->h) || c->w <= 0 || c->h <= 0) continue;
            f32 l = c->x, t = c->y, r = c->x + c->w, b = c->y + c->h;
            if (!isfinite(r) || !isfinite(b) || r <= 0 || b <= 0 || l >= W || t >= H) continue;
            if (l < 0) l = 0;
            if (t < 0) t = 0;
            if (r > W) r = W;
            if (b > H) b = H;
            n = MagGpuQuad(n, (f32)(int)l, (f32)(int)t, (f32)(int)r, (f32)(int)b, 0, 0, 1, 1, c->color, 1);
        } break;
        case MAG_FRAME_TEXT: {
            int tx, ty, tw, th;
            view = MagGpuTextView(c, &tx, &ty, &tw, &th);
            if (!view) continue;
            n = MagGpuQuad(n, (f32)tx, (f32)ty, (f32)(tx + tw), (f32)(ty + th), 0, 0, 1, 1, c->color, 1);
        } break;
        case MAG_FRAME_IMAGE: {
            const MagImage* im = MagImageAt(c->image);
            f32 uv[4];
            view = im ? MagGpuSource(c->image, im, smooth, uv) : NULL;
            if (!im || !view || c->w <= 0 || c->h <= 0 || c->width <= 0 || c->height <= 0) continue;
            f32 x0 = floorf(c->x), y0 = floorf(c->y), x1 = floorf(x0 + (f32)c->width * c->w),
                y1 = floorf(y0 + (f32)c->height * c->h); // yazilim cizicinin sag/alt kirpmasi
            n = MagGpuQuad(n, x0, y0, x1, y1, (uv[0] + (f32)c->sx) / uv[2], (uv[1] + (f32)c->sy) / uv[3],
                           (uv[0] + (f32)c->sx + (x1 - x0) / c->w) / uv[2], (uv[1] + (f32)c->sy + (y1 - y0) / c->h) / uv[3],
                           0xFFFFFF, 1);
            source[0] = uv[0] + (f32)c->sx, source[1] = uv[1] + (f32)c->sy;
        } break;
        case MAG_FRAME_IMAGE_X: {
            const MagImage* im = MagImageAt(c->image);
            f32 uv[4];
            view = im ? MagGpuSource(c->image, im, smooth, uv) : NULL;
            if (!im || !view) continue;
            n = MagGpuRotated(n, c, uv);
            source[0] = uv[0] + (f32)c->sx, source[1] = uv[1] + (f32)c->sy;
        } break;
        case MAG_FRAME_SHADOW: {
            const MagImage* im = MagImageAt(c->image);
            f32 uv[4];
            view = im ? MagGpuSource(c->image, im, smooth, uv) : NULL;
            if (!im || !view) continue;
            n = MagGpuShadow(n, c, uv);
        } break;
        case MAG_FRAME_FADE: n = MagGpuQuad(n, 0, 0, W, H, 0, 0, 1, 1, 0, c->w > 1 ? 1 : c->w); break;
        case MAG_FRAME_TILES: {
            int cursor = 0;
            MagTileQuad q;
            const MagImage* im = NULL; // 25.3a: hucreler, MAG_FRAME_IMAGE ile ayni hesap
            f32 uv[4] = {0, 0, 1, 1};
            while (MagTilesNext(c, &cursor, &q)) {
                if (!im) {
                    im = MagImageAt(q.image);
                    view = im ? MagGpuSource(q.image, im, false, uv) : NULL;
                    if (!im || !view) break;
                }
                f32 x0 = floorf(q.x), y0 = floorf(q.y), x1 = floorf(x0 + (f32)q.width * q.kx),
                    y1 = floorf(y0 + (f32)q.height * q.ky);
                n = MagGpuQuad(n, x0, y0, x1, y1, (uv[0] + (f32)q.sx) / uv[2], (uv[1] + (f32)q.sy) / uv[3],
                               (uv[0] + (f32)q.sx + (x1 - x0) / q.kx) / uv[2], (uv[1] + (f32)q.sy + (y1 - y0) / q.ky) / uv[3],
                               0xFFFFFF, 1);
            }
        } break;
        }
        if (n == before) continue;
        if (c->fade)
            for (int v = before; v < n; ++v) mag_gpu_vertices[v].o = (f32)(255 - c->fade) / 255.0f;
        if (shrink)
            for (int v = before; v < n; ++v) {
                mag_gpu_vertices[v].r = source[0], mag_gpu_vertices[v].g = source[1];
                mag_gpu_vertices[v].b = source[0] + (f32)c->width, mag_gpu_vertices[v].a = source[1] + (f32)c->height;
            }
        if (op_count && ops[op_count - 1].kind == 0 && ops[op_count - 1].view == view && ops[op_count - 1].filter == filter)
            ops[op_count - 1].count += n - before;
        else {
            ops[op_count].kind = 0;
            ops[op_count].start = before;
            ops[op_count].count = n - before;
            ops[op_count].view = view;
            ops[op_count].filter = filter;
            ++op_count;
        }
    }
    if (mag_gpu
            .windowed) { // pencere: hedefin arka tampondaki dikdortgeni (kose konumlari oyun tamponu olcusunde; gorus alani pencere)
        RECT client = {0};
        GetClientRect(mag_gpu.window, &client);
        if (!MagGpuResize(client.right, client.bottom)) return false;
        int view[4];
        Engine_ViewRect(mag_gpu.client_w, mag_gpu.client_h, mag_gpu.width, mag_gpu.height, view);
        f32 kx = W / (f32)mag_gpu.client_w, ky = H / (f32)mag_gpu.client_h;
        present = n;
        n = MagGpuQuad(n, (f32)view[0] * kx, (f32)view[1] * ky, (f32)(view[0] + view[2]) * kx, (f32)(view[1] + view[3]) * ky, 0,
                       0, 1, 1, 0xFFFFFF, 1);
        if (n == present) present = -1;
    }
    D3D11_MAPPED_SUBRESOURCE map;
    HRESULT hr = ID3D11DeviceContext_Map(x, (ID3D11Resource*)mag_gpu.vertices, 0, D3D11_MAP_WRITE_DISCARD, 0, &map);
    if (FAILED(hr)) return false;
    memcpy(map.pData, mag_gpu_vertices, (size_t)n * sizeof(MagGpuVertex));
    ID3D11DeviceContext_Unmap(x, (ID3D11Resource*)mag_gpu.vertices, 0);
    // Gecis 2: islemler sirayla. Gorunum varsa dunya once ara sahneye.
    ID3D11RenderTargetView* rt = look ? mag_gpu.scene_rtv : mag_gpu.rtv;
    ID3D11ShaderResourceView* none[4] = {NULL, NULL, NULL, NULL};
    f32 black[4] = {0, 0, 0, 0};
    ID3D11DeviceContext_OMSetRenderTargets(x, 1, &rt, NULL);
    ID3D11DeviceContext_ClearRenderTargetView(x, rt, black);
    for (int k = 0; k < op_count; ++k) {
        const MagGpuOp* o = &ops[k];
        if (o->kind == 1) {
            f32 c4[4] = {(f32)((o->color >> 16) & 255) / 255.0f, (f32)((o->color >> 8) & 255) / 255.0f,
                         (f32)(o->color & 255) / 255.0f, 0};
            ID3D11DeviceContext_ClearRenderTargetView(x, rt, c4);
            continue;
        }
        if (o->kind == 3) { // kirpma: yazilim ciziciyle ayni tam piksel dikdortgen
            const MagFrameCommand* c = o->look;
            D3D11_RECT r = whole;
            if (c->w >= 0) {
                r.left = (LONG)Clamp(c->x, 0, W);
                r.top = (LONG)Clamp(c->y, 0, H);
                r.right = (LONG)Clamp(c->x + c->w, (f32)r.left, W);
                r.bottom = (LONG)Clamp(c->y + c->h, (f32)r.top, H);
            }
            ID3D11DeviceContext_RSSetScissorRects(x, 1, &r);
            continue;
        }
        if (o->kind == 4) { // renk donusumu: hedefin kopyasindan yine hedefe (vision.c)
            f32 m[3][4];
            MagVisionMatrix(o->look->sx, o->look->sy, m);
            D3D11_MAPPED_SUBRESOURCE pm;
            if (FAILED(ID3D11DeviceContext_Map(x, (ID3D11Resource*)mag_gpu.post_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &pm)))
                return false;
            memcpy(pm.pData, m, sizeof(m));
            ID3D11DeviceContext_Unmap(x, (ID3D11Resource*)mag_gpu.post_cb, 0);
            ID3D11DeviceContext_CopyResource(x, (ID3D11Resource*)mag_gpu.scene, (ID3D11Resource*)mag_gpu.target);
            ID3D11DeviceContext_PSSetShaderResources(x, 0, 1, &mag_gpu.scene_srv);
            ID3D11DeviceContext_PSSetConstantBuffers(x, 1, 1, &mag_gpu.post_cb);
            ID3D11DeviceContext_PSSetShader(x, mag_gpu.vision_ps, NULL, 0);
            ID3D11DeviceContext_Draw(x, (UINT)o->count, (UINT)o->start);
            ++calls;
            ID3D11DeviceContext_PSSetShaderResources(x, 0, 1, none);
            ID3D11DeviceContext_PSSetShader(x, mag_gpu.ps, NULL, 0);
            continue;
        }
        if (o->kind == 2) { // son islem: ara sahne -> hedef (look.c ile ayni hesap)
            const MagFrameCommand* c = o->look;
            const MagImage* li = c->image >= 0 ? MagImageAt(c->image) : NULL;
            int s = li && li->height >= 2 && li->width == li->height * li->height ? li->height : 0;
            ID3D11ShaderResourceView* lut = s ? MagGpuImage(c->image) : NULL;
            if (!lut) s = 0;
            f32 p[12 + 8 * MAG_LIGHTS] = {(f32)c->sx, c->px, c->w, c->h, 0, (f32)s, W, H, c->deg, (f32)c->width, 0, 0};
            u32 seed = (u32)c->sy;
            memcpy(&p[4], &seed, 4);
            const u32* relief =
                c->deg > 0 && c->width ? MagReliefBuild((int)(c - mag_frame.commands), mag_gpu.width, mag_gpu.height) : NULL;
            const bool raised = relief && MagGpuRelief(relief);
            p[10] = raised ? 1.0f : 0.0f;
            bool walled = false;
            for (int j = 0; j < c->width && j < MAG_LIGHTS; ++j) {
                const MagFrameLight* l = &mag_frame.lights[j];
                f32* q = &p[12 + 8 * j];
                q[0] = l->x;
                q[1] = l->y;
                q[2] = l->r;
                q[4] = l->red;
                q[5] = l->green;
                q[6] = l->blue;
                q[7] = l->soft;
                walled = walled || l->soft > 0;
            } // isiklar (22.5a)
            if (walled) {
                D3D11_MAPPED_SUBRESOURCE sm;
                if (FAILED(ID3D11DeviceContext_Map(x, (ID3D11Resource*)mag_gpu.shade, 0, D3D11_MAP_WRITE_DISCARD, 0, &sm)))
                    return false;
                for (int j = 0; j < c->width && j < MAG_LIGHTS; ++j)
                    memcpy((u8*)sm.pData + (size_t)j * sm.RowPitch, mag_frame.shade[j], sizeof(mag_frame.shade[j]));
                ID3D11DeviceContext_Unmap(x, (ID3D11Resource*)mag_gpu.shade, 0);
            }
            D3D11_MAPPED_SUBRESOURCE pm;
            if (FAILED(ID3D11DeviceContext_Map(x, (ID3D11Resource*)mag_gpu.post_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &pm)))
                return false;
            memcpy(pm.pData, p, sizeof(p));
            ID3D11DeviceContext_Unmap(x, (ID3D11Resource*)mag_gpu.post_cb, 0);
            rt = mag_gpu.rtv;
            ID3D11DeviceContext_OMSetRenderTargets(x, 1, &rt, NULL);
            ID3D11ShaderResourceView* views[4] = {mag_gpu.scene_srv, lut ? lut : mag_gpu.white, mag_gpu.shade_srv,
                                                  raised ? mag_gpu.relief_srv : NULL};
            ID3D11DeviceContext_PSSetShaderResources(x, 0, 4, views);
            ID3D11DeviceContext_PSSetConstantBuffers(x, 1, 1, &mag_gpu.post_cb);
            ID3D11DeviceContext_PSSetShader(x, mag_gpu.post_ps, NULL, 0);
            ID3D11DeviceContext_Draw(x, (UINT)o->count, (UINT)o->start);
            ++calls;
            ID3D11DeviceContext_PSSetShaderResources(x, 0, 4, none);
            ID3D11DeviceContext_PSSetShader(x, mag_gpu.ps, NULL, 0);
            continue;
        }
        ID3D11ShaderResourceView* view = o->view;
        ID3D11DeviceContext_PSSetShaderResources(x, 0, 1, &view);
        ID3D11DeviceContext_PSSetSamplers(x, 0, 1, o->filter == 1 ? &mag_gpu.linear : &mag_gpu.sampler);
        if (o->filter == 2) ID3D11DeviceContext_PSSetShader(x, mag_gpu.area_ps, NULL, 0);
        ID3D11DeviceContext_Draw(x, (UINT)o->count, (UINT)o->start);
        if (o->filter == 2) ID3D11DeviceContext_PSSetShader(x, mag_gpu.ps, NULL, 0);
        ++calls;
    }
    mag_metrics.draw_calls = calls; // 27.4: olcum paneli
    mag_metrics.atlas_pages = mag_atlas.pages;
    ID3D11DeviceContext_PSSetSamplers(x, 0, 1, &mag_gpu.sampler);
    if (present >= 0) { // hedef -> pencere (nokta ornekleme; kenarlar siyah)
        D3D11_VIEWPORT pv = {0, 0, (f32)mag_gpu.client_w, (f32)mag_gpu.client_h, 0, 1};
        ID3D11DeviceContext_OMSetRenderTargets(x, 1, &mag_gpu.back_rtv, NULL);
        ID3D11DeviceContext_RSSetViewports(x, 1, &pv);
        const D3D11_RECT client_box = {0, 0, mag_gpu.client_w, mag_gpu.client_h};
        ID3D11DeviceContext_RSSetScissorRects(x, 1, &client_box);
        ID3D11DeviceContext_OMSetBlendState(x, mag_gpu.opaque, blend, 0xFFFFFFFF);
        ID3D11DeviceContext_ClearRenderTargetView(x, mag_gpu.back_rtv, black);
        ID3D11DeviceContext_PSSetShaderResources(x, 0, 1, &mag_gpu.target_srv);
        if (mag_art_smooth) ID3D11DeviceContext_PSSetSamplers(x, 0, 1, &mag_gpu.linear); // boyali: pencereye yumusak buyutme
        ID3D11DeviceContext_Draw(x, 6, (UINT)present);
        ID3D11DeviceContext_PSSetSamplers(x, 0, 1, &mag_gpu.sampler);
        ID3D11DeviceContext_PSSetShaderResources(x, 0, 2, none);
        ID3D11DeviceContext_RSSetViewports(x, 1, &vp);
        ID3D11DeviceContext_OMSetBlendState(x, mag_gpu.blend, blend, 0xFFFFFFFF);
    }
    mag_gpu.render_us = MagNowUs() - begin;
    hr = ID3D11Device_GetDeviceRemovedReason(mag_gpu.device);
    if (FAILED(hr) || mag_gpu.lost_test) {
        mag_gpu.lost_test = false;
        return false;
    }
    return true;
}
// Pencereye: ciz + sun; kayipta yeniden kur (bir kez), olmazsa yazilim yolu (false: cagiran kareyi yazilimla isler).
static bool MagGpuPresent(void) {
    if (!mag_gpu.active) return false;
    bool ok = MagGpuDraw();
    HRESULT hr = ok ? IDXGISwapChain_Present(mag_gpu.swap, 1, 0) : DXGI_ERROR_DEVICE_REMOVED;
    if (SUCCEEDED(hr)) return true;
    ++mag_gpu.recreated;
    if (!MagGpuInit(mag_gpu.window, mag_gpu.width, mag_gpu.height, mag_gpu.warp)) {
        mag_gpu.failed = true;
        return false;
    }
    if (MagGpuDraw() && SUCCEEDED(IDXGISwapChain_Present(mag_gpu.swap, 1, 0))) return true;
    mag_gpu.failed = true;
    MagGpuReleaseAll();
    return false;
}
// Ekransiz: ciz ve geri oku (B8G8R8A8 -> yazilim tamponu duzeni; ust bayt sifir). Kayipta yeniden kurar.
static bool MagGpuReadback(u32* out) {
    if (!mag_gpu.active) return false;
    if (!MagGpuDraw()) {
        ++mag_gpu.recreated;
        if (!MagGpuInit(NULL, mag_gpu.width, mag_gpu.height, mag_gpu.warp) || !MagGpuDraw()) {
            mag_gpu.failed = true;
            return false;
        }
    }
    ID3D11DeviceContext_CopyResource(mag_gpu.context, (ID3D11Resource*)mag_gpu.staging, (ID3D11Resource*)mag_gpu.target);
    D3D11_MAPPED_SUBRESOURCE map;
    if (FAILED(ID3D11DeviceContext_Map(mag_gpu.context, (ID3D11Resource*)mag_gpu.staging, 0, D3D11_MAP_READ, 0, &map)))
        return false;
    for (int y = 0; y < mag_gpu.height; ++y) {
        const u32* row = (const u32*)((const u8*)map.pData + (size_t)y * map.RowPitch);
        for (int x = 0; x < mag_gpu.width; ++x) out[y * mag_gpu.width + x] = row[x] & 0xFFFFFF;
    }
    ID3D11DeviceContext_Unmap(mag_gpu.context, (ID3D11Resource*)mag_gpu.staging, 0);
    return true;
}
