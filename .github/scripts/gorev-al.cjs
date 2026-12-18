// "Bunu alıyorum" / "Bunu bırakıyorum" yorumlarına göre görevi atar ya da boşa çıkarır.
// .github/workflows/gorev-al.yml tarafından çalıştırılır.
// Dönüş: 'atandi' | 'birakildi' | 'zaten' | 'dolu' | 'kapali' | 'atanmamis' | 'yok'

const AL = /bunu\s+al[ıi]yorum/;
const BIRAK = /bunu\s+b[ıi]rak[ıi]yorum/;

module.exports = async ({ github, context }) => {
  const { issue, comment } = context.payload;
  if (!issue || !comment || issue.pull_request) return 'yok';
  if (comment.user.type === 'Bot') return 'yok';

  // Türkçe büyük/küçük harf: "BUNU ALIYORUM" → "bunu alıyorum"
  const text = (comment.body || '').toLocaleLowerCase('tr');
  const al = AL.test(text);
  const birak = BIRAK.test(text);
  if (!al && !birak) return 'yok';

  const { owner, repo } = context.repo;
  const issue_number = issue.number;
  const user = comment.user.login;
  const assignees = (issue.assignees || []).map((a) => a.login);

  const react = (content) => github.rest.reactions.createForIssueComment({ owner, repo, comment_id: comment.id, content });
  const say = (body) => github.rest.issues.createComment({ owner, repo, issue_number, body });

  if (issue.state === 'closed') {
    await say(`@${user} bu görev zaten tamamlandı 🎉 [Görev panosundan](https://github.com/orgs/HappyHackingSpace/projects/21) açık bir görev seçebilirsin.`);
    return 'kapali';
  }

  if (al) {
    if (assignees.includes(user)) {
      await react('+1');
      return 'zaten';
    }
    if (assignees.length) {
      await react('eyes');
      await say(
        `@${user} bu görev şu an ${assignees.map((a) => '@' + a).join(', ')} üzerinde. ` +
          `Birlikte çalışmak istersen buradan konuşabilirsiniz ya da [görev panosundan](https://github.com/orgs/HappyHackingSpace/projects/21) başka bir görev seçebilirsin.`,
      );
      return 'dolu';
    }
    await github.rest.issues.addAssignees({ owner, repo, issue_number, assignees: [user] });
    await react('+1');
    await say(
      `✅ Görev @${user} kişisine atandı, kolay gelsin!\n\n` +
        `- PR açarken açıklamaya \`Closes #${issue_number}\` yaz; PR birleşince görev otomatik kapanır.\n` +
        `- Vazgeçersen **"Bunu bırakıyorum"** yazman yeterli; görev tekrar boşa düşer.`,
    );
    return 'atandi';
  }

  // Bırakma
  if (!assignees.includes(user)) return 'atanmamis';
  await github.rest.issues.removeAssignees({ owner, repo, issue_number, assignees: [user] });
  await react('+1');
  await say(`👋 @${user} görevi bıraktı; görev tekrar boşta. İsteyen **"Bunu alıyorum"** yazarak alabilir.`);
  return 'birakildi';
};
