# Como contribuir com o Aesir Radar

[Crie um fork do projeto](https://github.com/xdanng/aesir-radar/fork) para desenvolver na sua conta. Você pode enviar propostas sem acesso de escrita ao repositório original.

## Preparar o ambiente

No Windows x64, instale Git, PowerShell 7 e Zig 0.13.0. No PowerShell, substitua SEU_USUARIO pelo nome da sua conta.

```powershell
git clone https://github.com/SEU_USUARIO/aesir-radar.git
Set-Location aesir-radar
git switch -c minha-alteracao
./local.ps1
```

O script gera `RadarLocal.exe` sem as artes, gravações e atualizações automáticas da distribuição oficial. Consulte o [README](README.md) para integrar recursos próprios.

## Testar a agenda e o farm

Execute os testes abaixo na raiz do projeto. Cada processo usa uma pasta temporária para separar os dados de teste da sessão pessoal. O código de saída esperado é zero.

```powershell
$exe = (Resolve-Path ./RadarLocal.exe).Path
foreach ($modo in '/verify', '/verifyfarm') {
    $pasta = New-Item -ItemType Directory -Path (Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString()))
    $info = [Diagnostics.ProcessStartInfo]::new($exe, $modo)
    $info.UseShellExecute = $false
    $info.WorkingDirectory = $pasta.FullName
    $info.Environment['LOCALAPPDATA'] = $pasta.FullName
    $processo = [Diagnostics.Process]::Start($info)
    $processo.WaitForExit()
    if ($processo.ExitCode -ne 0) { throw "Falha em $modo" }
    Join-Path $pasta.FullName 'preview.bmp'
}
```

## Enviar a alteração

1. Confira os arquivos com `git status` e revise o código com `git diff`. A lista de arquivos permitidos em `.gitignore` é restrita. Se criar um arquivo de código, inclua o caminho correspondente nessa lista.
2. Faça o commit dos arquivos previstos e envie a branch com `git push -u origin minha-alteracao`.
3. [Abra um pull request](https://github.com/xdanng/aesir-radar/compare) usando **compare across forks**. Selecione sua branch como origem e `xdanng/aesir-radar` na branch `main` como destino.
4. Descreva a mudança e os testes. Para mudanças na interface, use imagens sem dados pessoais. Para mudanças nas consultas ao servidor, informe a frequência de acesso antes e depois.

Mantenha chaves privadas, credenciais e registros reais de personagens fora das contribuições. Preserve os avisos da [licença MIT](LICENSE) e as licenças dos componentes de terceiros.
